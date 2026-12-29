/* game/roles/CWarriorBehavior_Search.cpp - the handlers of the warrior-state records (CWarriorBehavior::Record): the tests
   canSearch and keepsTarget and the target searches findNear and findFar, with the two building helpers of the searches
   (0x47C6D0, 0x47C7A0). The record table 0x778A68 is filled with these addresses by the static initializer at 0x47A5F0.

   The searches return the object id of the target (0 or -1 for none). The "far" ones also write the packed position
   (y << 16) + x to walk to. */
#include "game/cheats/PlayerManacoptersFlag.hpp"
#include "s4.h"
#include "msvc6_runtime.hpp"
#include "game/roles/CWarriorBehavior.hpp"
#include "game/roles/settlers/CSoldierRole.hpp"
#include "game/CPlayerManager.hpp"
#include "game/CGameType.hpp"
#include "game/map/HexOffset.hpp"
#include "game/map/NeighbourStrides.hpp"
#include "game/map/NeighbourWalk.hpp"
#include "game/map/TileRecord.hpp"
#include "game/roles/settlers/CSoldierRole.hpp"
#include "util/CRandom.hpp"
#include "game/info/CPlayerInfo.hpp"
#include "game/RaceKind.hpp"
#include "game/RttiTypes.hpp"
#include "game/ai/AIMaskTables.hpp"
#include "game/buildings/BuildingFootprint.hpp"
#include "game/map/HexDistance.hpp"
#include "game/map/Landscape.hpp"
#include "game/map/NeighbourStrides.hpp"
#include "game/movement/WalkTables.hpp"
#include "game/objects/CSettler.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/objects/ObjectFlags.hpp"
#include "game/objects/ObjectKind.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/simulation/FilteredObjectIterator.hpp"
#include "game/simulation/FlyingEntityBuckets.hpp"

using game::simulation::ObjectBase;
using game::simulation::ObjectFlags;

namespace game {
namespace roles {

namespace {

/* the sub-kind of the flying entities that the searches look for (FlyingEntityBuckets), and the race that owns them */
constexpr int kFlyingTargetSub = 1;
#if !S4R_PLAYER_MANACOPTERS
constexpr int32_t kRaceWithFlyingTargets = static_cast<int32_t>(game::RaceKind::DarkTribe);
#endif
/* the ring steps 1 to 6 are the neighbours, 7 to 18 the second ring (entries of WalkTables::RingOffsets) */
constexpr int kFirstRingEnd = 7;
constexpr int kSecondRingEnd = 19;
/* the cell words 1 to 6 are markers, not object ids (FindNearTarget) */
constexpr uint32_t kLastCellMarker = 6;
/* the object slot that returns the health cap */
constexpr int kHealthCapSlot = 11;

/* the player's bit of the player masks: (1 << p) >> 1 */
uint32_t PlayerBit(const ObjectBase *obj)
{
    return (1u << obj->Player()) >> 1;
}

bool IsBelowHealthCap(ObjectBase *obj)
{
    using HealthCapFn = int32_t(CC_THISCALL *)(ObjectBase *);
    return static_cast<int32_t>(obj->health) < reinterpret_cast<HealthCapFn>(VFUNC(obj, kHealthCapSlot))(obj);
}

/* the settler's role as a soldier role whose byte +0x49 is set (such a soldier also targets wounded allies), or false */
bool HelpsWoundedAllies(ObjectBase *settler)
{
    /* the original casts at run time; the classes have no runtime type data, so the role id is compared */
    auto *const role = static_cast<game::roles::ISettlerRole *>(static_cast<game::simulation::CSettler *>(settler)->role);
    const settlers::CSoldierRole *const soldier =
        role != nullptr && settlers::CSoldierRole::IsSoldierRoleId(static_cast<game::roles::SettlerRoleId>(role->VirtualRoleId()))
            ? static_cast<settlers::CSoldierRole *>(role)
            : nullptr;
    return soldier != nullptr && soldier->attackCharges > 0;
}

/* the object id of the cell (x, y) of the spiral search, 0 when the cell is outside the map */
uint32_t CellIdAt(int32_t x, int32_t y)
{
    const uint32_t width = static_cast<uint32_t>(game::map::Landscape::Get().Size());
    if (static_cast<uint32_t>(y) >= width || static_cast<uint32_t>(x) >= width)
        return 0;
    return game::map::Landscape::Get().CellWords()[width * static_cast<uint32_t>(y) + static_cast<uint32_t>(x)];
}

/* the number of cells of the disc of a radius: the spiral index of the first cell beyond it */
int32_t DiscCellCount(int32_t radius)
{
    return 3 * (radius + 1) * radius + 1;
}

}

/* 0x47B550 and 0x47B560 (identical; thiscall, one argument, not read; ret 4): canSearch that always allows the search */
bool CWarriorBehavior::AlwaysSearches()
{
    return true;
}

/* 0x47B760 and 0x47B770 (identical; thiscall, two arguments, not read; ret 8): keepsTarget that never keeps one */
bool CWarriorBehavior::NeverKeepsTarget()
{
    return false;
}

/* 0x47B6A0 (thiscall, the settler and the target id; ret 8). Without a soldier role that helps wounded allies the answer is
   no. A wounded allied settler is kept; any other target goes to InReach. */
bool CWarriorBehavior::KeepsTargetOrPatient(ObjectBase *settler, uint32_t targetId)
{
    const uint32_t allyMask = game::ai::AIMaskTables::PlayerMasks()[settler->Player()];
    if (!HelpsWoundedAllies(settler))
        return false;
    if (static_cast<int32_t>(targetId) > 0) {
        ObjectBase *const entry = game::simulation::CObjectList::Instance()[targetId];
        if (entry->kind == game::simulation::ObjectKind::Settler && entry->HasFlag(ObjectFlags::Bit25)
            && (allyMask & PlayerBit(entry)) != 0 && IsBelowHealthCap(entry))
            return true;
    }
    return InReach(settler, targetId);
}

/* 0x47C0C0 (thiscall, the settler; ret 4). The six neighbour cells first: the accepted enemy of the highest class priority
   wins. When exactly one neighbour held a marker and no enemy was found, the second ring is searched and its first accepted
   enemy is returned. Otherwise the result is -1, minus one for each marker (or the id found). */
int32_t CWarriorBehavior::FindNearTarget(ObjectBase *settler)
{
    const uint32_t cell = settler->CellIndex();
    const Record *const rec = reinterpret_cast<const Record *>(record);
    const uint32_t recordMask = rec->refusedClasses;
    const uint32_t enemies = game::ai::AIMaskTables::SearchMasks()[settler->Player()];
    const int *const ring = game::movement::WalkTables::RingOffsets();
    int32_t best = -1;
    int32_t bestPriority = 0;
    for (int k = 1; k < kFirstRingEnd; ++k) {
        const uint32_t id = game::map::Landscape::Get().CellWords()[cell + ring[k]];
        if (id == 0)
            continue;
        if (id <= kLastCellMarker) {
            if (best < 0)
                --best;
            continue;
        }
        ObjectBase *const entry = game::simulation::CObjectList::Instance()[id];
        if ((enemies & PlayerBit(entry)) == 0 || !EntryPasses(entry, recordMask))
            continue;
        const int32_t priority = rec->classPriority[static_cast<int>(entry->FlagClass())];
        if (priority > bestPriority) {
            best = static_cast<int32_t>(id);
            bestPriority = priority;
        }
    }
    if (best != -2)
        return best;

    for (int k = kFirstRingEnd; k < kSecondRingEnd; ++k) {
        const uint32_t id = game::map::Landscape::Get().CellWords()[cell + ring[k]];
        if (id == 0)
            continue;
        ObjectBase *const entry = game::simulation::CObjectList::Instance()[id];
        if ((enemies & PlayerBit(entry)) != 0 && EntryPasses(entry, recordMask))
            return static_cast<int32_t>(id);
    }
    return -1;
}

/* 0x47C3F0 (thiscall, the settler; ret 4). The spiral from the ring of the minimum distance to the end of the ring of the
   maximum distance: the accepted enemy of the highest class priority. A priority of 8 or more ends the search at once; one of
   4 or more ends it 200 cells further on. -1 for none or without a minimum distance. */
int32_t CWarriorBehavior::FindRangedTarget(ObjectBase *settler)
{
    const Record *const rec = reinterpret_cast<const Record *>(record);
    const int32_t minRange = rec->level1C;
    if (minRange <= 0)
        return -1;
    int32_t best = -1;
    int32_t bestPriority = 0;
    const int32_t baseX = settler->pos.X();
    const int32_t baseY = settler->pos.Y();
    const uint32_t enemies = game::ai::AIMaskTables::SearchMasks()[settler->Player()];
    const uint32_t recordMask = rec->refusedClasses;
    int32_t end = DiscCellCount(rec->range20);
    int32_t i = DiscCellCount(minRange - 1);
    if (i >= end)
        return best;
    int32_t shortened = i + 200;
    const game::map::NeighbourStrides::RingStep *const steps = game::map::NeighbourStrides::RingSteps();
    do {
        const uint32_t id = CellIdAt(baseX + steps[i].dx, baseY + steps[i].dy);
        if (id != 0) {
            ObjectBase *const entry = game::simulation::CObjectList::Instance()[id];
            if ((enemies & PlayerBit(entry)) != 0 && EntryPasses(entry, recordMask)) {
                const int32_t priority = rec->classPriority[static_cast<int>(entry->FlagClass())];
                if (priority > bestPriority) {
                    best = static_cast<int32_t>(id);
                    bestPriority = priority;
                    if (priority >= 8)
                        break;
                    if (priority >= 4 && shortened < end)
                        end = shortened;
                }
            }
        }
        ++i;
        ++shortened;
    } while (i < end);
    return best;
}

/* 0x47C2B0 (thiscall, the settler; ret 4). FindRangedTarget, then the nearest flying entity of an enemy Dark Tribe player (with S4R_PLAYER_MANACOPTERS: of any enemy)
   inside the maximum distance. The flying one wins unless the ranged target has a class priority above 3. */
int32_t CWarriorBehavior::FindRangedOrFlyingTarget(ObjectBase *settler)
{
    const int32_t ranged = FindRangedTarget(settler);
    const int32_t x = settler->pos.X();
    const int32_t y = settler->pos.Y();
    const Record *const rec = reinterpret_cast<const Record *>(record);
    int32_t bestDistance = rec->range20;
    int32_t flying = -1;
    const uint32_t ownBit = PlayerBit(settler);
    if (game::CPlayerManager::NumPlayers() < 1)
        return ranged;
    for (int player = 1; player <= game::CPlayerManager::NumPlayers(); ++player) {
#if S4R_PLAYER_MANACOPTERS
        /* not in the original: it looks at Dark Tribe players only; others fly only the cheat's manacopters */
        if (game::ai::AIMaskTables::IsAllied(player, ownBit))
#else
        if (game::CPlayerManager::Info(player).race != kRaceWithFlyingTargets
            || game::ai::AIMaskTables::IsAllied(player, ownBit))
#endif
            continue;
        const int id = game::simulation::FlyingEntityBuckets::Instance().FindNearest(player, kFlyingTargetSub, x, y, 0);
        if (id == 0)
            continue;
        const ObjectBase *const entry = game::simulation::CObjectList::Instance()[id];
        if (!entry->HasFlag(ObjectFlags::Bit25))
            continue;
        const int32_t distance = game::map::HexDistance(entry->pos.X() - x, entry->pos.Y() - y);
        if (distance < bestDistance) {
            bestDistance = distance;
            flying = id;
        }
    }
    if (flying == -1)
        return ranged;
    if (ranged == -1)
        return flying;
    const ObjectBase *const entry = game::simulation::CObjectList::Instance()[ranged];
    return rec->classPriority[static_cast<int>(entry->FlagClass())] <= 3 ? flying : ranged;
}

/* 0x47C5C0 (thiscall, the settler; ret 4). A soldier that helps wounded allies takes the first wounded allied settler of the
   18 cells around; without one (or for other soldiers) FindNearTarget. */
int32_t CWarriorBehavior::FindNearPatientOrTarget(ObjectBase *settler)
{
    const uint32_t allyMask = game::ai::AIMaskTables::PlayerMasks()[settler->Player()];
    const uint32_t cell = static_cast<uint32_t>(settler->pos.Y()) * static_cast<uint32_t>(game::map::Landscape::Get().Size())
                          + static_cast<uint32_t>(settler->pos.X());
    if (HelpsWoundedAllies(settler)) {
        const int *const ring = game::movement::WalkTables::RingOffsets();
        for (int k = 1; k < kSecondRingEnd; ++k) {
            const uint32_t id = game::map::Landscape::Get().CellWords()[cell + ring[k]];
            if (id == 0)
                continue;
            ObjectBase *const entry = game::simulation::CObjectList::Instance()[id];
            if (entry->kind == game::simulation::ObjectKind::Settler && (allyMask & PlayerBit(entry)) != 0
                && IsBelowHealthCap(entry))
                return static_cast<int32_t>(id);
        }
    }
    return FindNearTarget(settler);
}

/* 0x47C6A0 (thiscall, the settler; ret 4): an enemy building with an approach cell within 2 cells, else FindRangedTarget */
int32_t CWarriorBehavior::FindNearBuildingOrRanged(ObjectBase *settler)
{
    int32_t found = FindBuildingTarget(settler, 0xF, 2, 1, nullptr);
    if (found <= 0)
        found = FindRangedTarget(settler);
    return found;
}

/* 0x47C930 (thiscall, the settler; ret 4): an enemy building whose approach cell the settler stands on, else -1 */
int32_t CWarriorBehavior::FindAdjacentBuilding(ObjectBase *settler)
{
    const int32_t found = FindBuildingTarget(settler, 0xF, 0, 0, nullptr);
    return found > 0 ? found : -1;
}

/* 0x47CAA0 (thiscall, the settler and the out position; ret 8). The spiral from just beyond the minimum distance to the end
   of the ring of the far range: the first accepted enemy, 0 for none. */
int32_t CWarriorBehavior::FindFarTarget(ObjectBase *settler, uint32_t *outPos)
{
    const Record *const rec = reinterpret_cast<const Record *>(record);
    const int32_t end = DiscCellCount(rec->farRange);
    const int32_t baseX = settler->pos.X();
    const int32_t baseY = settler->pos.Y();
    const uint32_t recordMask = rec->refusedClasses;
    const uint32_t enemies = game::ai::AIMaskTables::SearchMasks()[settler->Player()];
    const game::map::NeighbourStrides::RingStep *const steps = game::map::NeighbourStrides::RingSteps();
    for (int32_t i = DiscCellCount(rec->level1C); i < end; ++i) {
        const int32_t x = baseX + steps[i].dx;
        const int32_t y = baseY + steps[i].dy;
        const uint32_t id = CellIdAt(x, y);
        if (id == 0)
            continue;
        const ObjectBase *const entry = game::simulation::CObjectList::Instance()[id];
        if ((enemies & PlayerBit(entry)) == 0 || !EntryPasses(entry, recordMask))
            continue;
        if (outPos != nullptr)
            *outPos = (static_cast<uint32_t>(y) << 16) + static_cast<uint32_t>(x);
        return static_cast<int32_t>(id);
    }
    return 0;
}

/* 0x47C950 (thiscall, the settler and the out position; ret 8). FindFarTarget, then the flying entities of the enemy Dark
   Tribe players (with S4R_PLAYER_MANACOPTERS: of all enemies) inside the far range: a flying one, when there is one, wins and its position goes to the out position (which
   is not checked for null there). */
int32_t CWarriorBehavior::FindFarOrFlyingTarget(ObjectBase *settler, uint32_t *outPos)
{
    const int32_t ground = FindFarTarget(settler, outPos);
    const int32_t x = settler->pos.X();
    const int32_t y = settler->pos.Y();
    int32_t bestDistance = reinterpret_cast<const Record *>(record)->farRange;
    int32_t flying = -1;
    const uint32_t ownBit = PlayerBit(settler);
    if (game::CPlayerManager::NumPlayers() < 1)
        return ground;
    for (int player = 1; player <= game::CPlayerManager::NumPlayers(); ++player) {
#if S4R_PLAYER_MANACOPTERS
        /* not in the original: it looks at Dark Tribe players only; others fly only the cheat's manacopters */
        if (game::ai::AIMaskTables::IsAllied(player, ownBit))
#else
        if (game::CPlayerManager::Info(player).race != kRaceWithFlyingTargets
            || game::ai::AIMaskTables::IsAllied(player, ownBit))
#endif
            continue;
        const int id = game::simulation::FlyingEntityBuckets::Instance().FindNearest(player, kFlyingTargetSub, x, y, 0);
        if (id == 0)
            continue;
        const ObjectBase *const entry = game::simulation::CObjectList::Instance()[id];
        if (!entry->HasFlag(ObjectFlags::Bit25))
            continue;
        const int32_t entryX = entry->pos.X();
        const int32_t entryY = entry->pos.Y();
        const int32_t distance = game::map::HexDistance(entryX - x, entryY - y);
        if (distance < bestDistance) {
            bestDistance = distance;
            flying = id;
            *outPos = (static_cast<uint32_t>(entryY) << 16) + static_cast<uint32_t>(entryX);
        }
    }
    return flying != -1 ? flying : ground;
}

/* 0x47CC20 (thiscall, the settler and the out position; ret 8). As FindFarTarget, and a soldier that helps wounded allies
   also stops at a wounded allied settler. 0 for none. */
int32_t CWarriorBehavior::FindFarPatientOrTarget(ObjectBase *settler, uint32_t *outPos)
{
    const int32_t baseX = settler->pos.X();
    const int32_t baseY = settler->pos.Y();
    const uint32_t allyMask = game::ai::AIMaskTables::PlayerMasks()[settler->Player()];
    const uint32_t enemies = game::ai::AIMaskTables::SearchMasks()[settler->Player()];
    const Record *const rec = reinterpret_cast<const Record *>(record);
    const int32_t end = DiscCellCount(rec->farRange);
    const uint32_t recordMask = rec->refusedClasses;
    const bool helps = HelpsWoundedAllies(settler);
    const game::map::NeighbourStrides::RingStep *const steps = game::map::NeighbourStrides::RingSteps();
    for (int32_t i = DiscCellCount(rec->level1C); i < end; ++i) {
        const int32_t x = baseX + steps[i].dx;
        const int32_t y = baseY + steps[i].dy;
        const uint32_t id = CellIdAt(x, y);
        if (static_cast<int32_t>(id) <= 0)
            continue;
        ObjectBase *const entry = game::simulation::CObjectList::Instance()[id];
        const bool enemy = (enemies & PlayerBit(entry)) != 0 && EntryPasses(entry, recordMask);
        if (!enemy
            && !(helps && entry->kind == game::simulation::ObjectKind::Settler && entry->HasFlag(ObjectFlags::Bit25)
                 && (allyMask & PlayerBit(entry)) != 0 && IsBelowHealthCap(entry)))
            continue;
        if (outPos != nullptr)
            *outPos = (static_cast<uint32_t>(y) << 16) + static_cast<uint32_t>(x);
        return static_cast<int32_t>(id);
    }
    return 0;
}

/* 0x47CE60 (thiscall, the settler and the out position; ret 8): the second try of the far search. The ring of the minimum
   distance (radius = the record's level1C - 1; the disc before DiscCellCount(radius + 1)) is scanned from its first step: the
   first cell with an enemy that EntryPasses gives the id, and only then (whatever follows) one random draw is made. The
   direction is (the hit's step byte 3 + draw / 65536 % 3 + 2) % 6; the settler moves six steps that way (x + 6 dx, y + 6 dy)
   and the neighbour walk over 0x66E6EC up to the word at 0x66E5CE (inclusive) takes the first on-map cell whose tile sector
   word equals the sector word of the settler's own cell. Its (y << 16) + x goes to outPos (when not null). 0 when the ring
   has no enemy or the walk finds no cell; the ring's id otherwise. A ring count of 1 or less returns 0 before the draw. */
int32_t CWarriorBehavior::FindSecondFarTarget(ObjectBase *settler, uint32_t *outPos)
{
    const Record *const rec = reinterpret_cast<const Record *>(record);
    const int32_t ringCount = DiscCellCount(rec->level1C - 1);
    if (ringCount <= 1)
        return 0;
    const int32_t x = settler->pos.X();
    const int32_t y = settler->pos.Y();
    const uint32_t width = static_cast<uint32_t>(game::map::Landscape::Get().Size());
    const uint32_t enemies = game::ai::AIMaskTables::SearchMasks()[settler->Player()];
    const game::map::NeighbourStrides::RingStep *const steps = game::map::NeighbourStrides::RingSteps();

    int32_t found = 0;
    uint8_t hitStep = 0;
    for (int32_t i = 1; i < ringCount; ++i) {
        const uint32_t id = CellIdAt(x + steps[i].dx, y + steps[i].dy);
        if (id == 0)
            continue;
        const ObjectBase *const entry = game::simulation::CObjectList::Instance()[id];
        if ((enemies & PlayerBit(entry)) == 0 || !EntryPasses(entry, rec->refusedClasses))
            continue;
        found = static_cast<int32_t>(id);
        hitStep = static_cast<uint8_t>(steps[i].pad[1]);   /* the fourth byte of the step: the direction class */
        break;
    }
    if (found == 0)
        return 0;

    /* the generator of the game (CGameType's), one draw: the new seed; its upper word picks the direction */
    const uint32_t draw = game::CGameType::Running().random.Step();
    const uint32_t settlerCell = static_cast<uint32_t>(y) * width + static_cast<uint32_t>(x);
    const uint32_t settlerSector = game::map::TileRecord::At(game::map::Landscape::Get().TileIds()[settlerCell]).Sector();

    const uint32_t roll = (draw >> 16) % 3u;
    const uint32_t direction = (static_cast<uint32_t>(hitStep) + roll + 2u) % 6u;
    const game::map::HexOffset &step = game::map::HexOffset::Neighbours()[direction];
    const int32_t walkX = x + 6 * step.dx;
    const int32_t walkY = y + 6 * step.dy;

    /* the walk over the neighbours: indexes 0 to the word at 0x66E5CE (inclusive); the first on-map cell whose tile sector word
       is the settler's sector word wins */
    game::map::NeighbourWalk walk;
    walk.index = 0;
    walk.baseX = walkX;
    walk.baseY = walkY;
    walk.end = static_cast<int32_t>(game::roles::settlers::CSoldierRole::NeighbourWalkLimit());
    int32_t cellX = 0;
    int32_t cellY = 0;
    while (walk.Step(&cellX, &cellY)) {
        const uint32_t tileId = game::map::Landscape::Get().TileIds()[static_cast<uint32_t>(cellY) * width
                                                                    + static_cast<uint32_t>(cellX)];
        if (game::map::TileRecord::At(tileId).Sector() != settlerSector)
            continue;
        if (outPos != nullptr)
            *outPos = (static_cast<uint32_t>(cellY) << 16) + static_cast<uint32_t>(cellX);
        return found;
    }
    return 0;
}

/* 0x47CE10 (thiscall, the settler and the out position; ret 8): an enemy building with an approach cell within 8, else
   FindFarTarget */
int32_t CWarriorBehavior::FindFarBuildingOrTarget(ObjectBase *settler, uint32_t *outPos)
{
    int32_t found = FindBuildingTarget(settler, 0x15, 8, 1, outPos);
    if (found <= 0)
        found = FindFarTarget(settler, outPos);
    return found;
}

/* 0x47CE40 (thiscall, the settler and the out position; ret 8): an enemy building with an approach cell within 12, cells that
   are taken counting as further away (the negative reach) */
int32_t CWarriorBehavior::FindFarBuilding(ObjectBase *settler, uint32_t *outPos)
{
    return FindBuildingTarget(settler, 0x15, -12, 0, outPos);
}

/* 0x47C6D0 (cdecl, five arguments; plain ret). The enemy buildings within `radius` of the settler (FilteredObjectIterator),
   except the Dark Tribe's: the one with the best approach cell. Returns its id (0 for none); outPos (when not null) gets the
   cell, 0 for none. */
int32_t CWarriorBehavior::FindBuildingTarget(ObjectBase *settler, int32_t radius, int32_t reach, uint32_t classFilter,
                                             uint32_t *outPos)
{
    const int32_t x = settler->pos.X();
    const int32_t y = settler->pos.Y();
    game::simulation::FilteredObjectIterator iterator;
    iterator.Start(x, y, radius, settler->Player(), static_cast<uint8_t>(classFilter));
    int32_t found = 0;
    int32_t best = 0x4000;
    uint32_t bestPos = 0;
    while (iterator.Next()) {
        if (iterator.object->Race() == game::RaceKind::DarkTribe)
            continue;
        if (RateApproachCells(x, y, reach, iterator.object, &best, &bestPos))
            found = static_cast<int32_t>(iterator.foundId);
    }
    if (outPos != nullptr)
        *outPos = bestPos;
    return found;
}

/* 0x47C7A0 (cdecl, six arguments; plain ret; al). The approach cells of the building's footprint record, seen from (x, y). The
   cell the settler stands on wins at once with the rating 0. Else a cell within |reach| is rated by its distance; with a
   negative reach a taken cell adds 8 and each taken neighbour 2. True when a cell beat *best; *best and *outPos are updated. */
bool CWarriorBehavior::RateApproachCells(int32_t x, int32_t y, int32_t reach, const ObjectBase *building, int32_t *best,
                                         uint32_t *outPos)
{
    const game::buildings::BuildingFootprint &footprint = game::buildings::BuildingFootprint::At(
        83u * static_cast<uint32_t>(building->Race()) + building->type);
    const int32_t buildingX = building->pos.X();
    const int32_t buildingY = building->pos.Y();
    const int32_t count = footprint.approachCount;
    const bool avoidTaken = reach < 0;
    const int32_t radius = reach < 0 ? -reach : reach;
    bool improved = false;
    for (int32_t i = 0; i < count; ++i) {
        const int32_t cellX = buildingX + footprint.approach[i].dx;
        const int32_t cellY = buildingY + footprint.approach[i].dy;
        const int32_t distance = game::map::HexDistance(cellX - x, cellY - y);
        const uint32_t packed = (static_cast<uint32_t>(cellY) << 16) + static_cast<uint32_t>(cellX);
        if (distance == 0) {
            *best = 0;
            *outPos = packed;
            return true;
        }
        if (distance > radius)
            continue;
        int32_t rating = distance;
        if (avoidTaken) {
            const uint16_t *const words = game::map::Landscape::Get().CellWords();
            const int32_t cell = game::map::Landscape::Get().Size() * cellY + cellX;
            if (words[cell] != 0)
                rating = distance + 8;
            const int *const neighbours = game::movement::WalkTables::NearOffsets();
            for (int n = 0; n < 6; ++n) {
                if (words[cell + neighbours[n]] != 0)
                    rating += 2;
            }
        }
        if (rating < *best) {
            *best = rating;
            improved = true;
            *outPos = packed;
        }
    }
    return improved;
}

}
}

/* the record handlers (thiscall on the mixin); no tail jumps, so that each keeps its own ret N */

uint8_t CC_THISCALL S4R_CWarriorBehavior_AlwaysSearches(game::roles::CWarriorBehavior *self, ObjectBase *settler)
{
    return game::roles::CWarriorBehavior::AlwaysSearches() ? 1 : 0;
}

uint8_t CC_THISCALL S4R_CWarriorBehavior_NeverKeepsTarget(game::roles::CWarriorBehavior *self, ObjectBase *settler,
                                                          uint32_t targetId)
{
    return game::roles::CWarriorBehavior::NeverKeepsTarget() ? 1 : 0;
}

uint8_t CC_THISCALL S4R_CWarriorBehavior_KeepsTargetOrPatient(game::roles::CWarriorBehavior *self, ObjectBase *settler,
                                                              uint32_t targetId)
{
    const bool keeps = self->KeepsTargetOrPatient(settler, targetId);
    S4R_NO_TAIL_JUMP();
    return keeps ? 1 : 0;
}

int32_t CC_THISCALL S4R_CWarriorBehavior_FindNearTarget(game::roles::CWarriorBehavior *self, ObjectBase *settler)
{
    const int32_t found = self->FindNearTarget(settler);
    S4R_NO_TAIL_JUMP();
    return found;
}

int32_t CC_THISCALL S4R_CWarriorBehavior_FindRangedTarget(game::roles::CWarriorBehavior *self, ObjectBase *settler)
{
    const int32_t found = self->FindRangedTarget(settler);
    S4R_NO_TAIL_JUMP();
    return found;
}

int32_t CC_THISCALL S4R_CWarriorBehavior_FindRangedOrFlyingTarget(game::roles::CWarriorBehavior *self, ObjectBase *settler)
{
    const int32_t found = self->FindRangedOrFlyingTarget(settler);
    S4R_NO_TAIL_JUMP();
    return found;
}

int32_t CC_THISCALL S4R_CWarriorBehavior_FindNearPatientOrTarget(game::roles::CWarriorBehavior *self, ObjectBase *settler)
{
    const int32_t found = self->FindNearPatientOrTarget(settler);
    S4R_NO_TAIL_JUMP();
    return found;
}

int32_t CC_THISCALL S4R_CWarriorBehavior_FindNearBuildingOrRanged(game::roles::CWarriorBehavior *self, ObjectBase *settler)
{
    const int32_t found = self->FindNearBuildingOrRanged(settler);
    S4R_NO_TAIL_JUMP();
    return found;
}

int32_t CC_THISCALL S4R_CWarriorBehavior_FindAdjacentBuilding(game::roles::CWarriorBehavior *self, ObjectBase *settler)
{
    const int32_t found = self->FindAdjacentBuilding(settler);
    S4R_NO_TAIL_JUMP();
    return found;
}

int32_t CC_THISCALL S4R_CWarriorBehavior_FindFarTarget(game::roles::CWarriorBehavior *self, ObjectBase *settler,
                                                       uint32_t *outPos)
{
    const int32_t found = self->FindFarTarget(settler, outPos);
    S4R_NO_TAIL_JUMP();
    return found;
}

int32_t CC_THISCALL S4R_CWarriorBehavior_FindFarOrFlyingTarget(game::roles::CWarriorBehavior *self, ObjectBase *settler,
                                                               uint32_t *outPos)
{
    const int32_t found = self->FindFarOrFlyingTarget(settler, outPos);
    S4R_NO_TAIL_JUMP();
    return found;
}

int32_t CC_THISCALL S4R_CWarriorBehavior_FindFarPatientOrTarget(game::roles::CWarriorBehavior *self, ObjectBase *settler,
                                                                uint32_t *outPos)
{
    const int32_t found = self->FindFarPatientOrTarget(settler, outPos);
    S4R_NO_TAIL_JUMP();
    return found;
}

int32_t CC_THISCALL S4R_CWarriorBehavior_FindFarBuildingOrTarget(game::roles::CWarriorBehavior *self, ObjectBase *settler,
                                                                 uint32_t *outPos)
{
    const int32_t found = self->FindFarBuildingOrTarget(settler, outPos);
    S4R_NO_TAIL_JUMP();
    return found;
}

int32_t CC_THISCALL S4R_CWarriorBehavior_FindFarBuilding(game::roles::CWarriorBehavior *self, ObjectBase *settler,
                                                         uint32_t *outPos)
{
    const int32_t found = self->FindFarBuilding(settler, outPos);
    S4R_NO_TAIL_JUMP();
    return found;
}

/* 0x47CE60 (thiscall, the settler and the out position; ret 8): the thunk of FindSecondFarTarget */
int32_t CC_THISCALL S4R_CWarriorBehavior_FindSecondFarTarget(game::roles::CWarriorBehavior *self, ObjectBase *settler, uint32_t *outPos)
{
    const int32_t found = self->FindSecondFarTarget(settler, outPos);
    S4R_NO_TAIL_JUMP();
    return found;
}

int32_t CC_CDECL S4R_CWarriorBehavior_FindBuildingTarget(ObjectBase *settler, int32_t radius, int32_t reach,
                                                         uint32_t classFilter, uint32_t *outPos)
{
    const int32_t found = game::roles::CWarriorBehavior::FindBuildingTarget(settler, radius, reach, classFilter, outPos);
    S4R_NO_TAIL_JUMP();
    return found;
}

uint8_t CC_CDECL S4R_CWarriorBehavior_RateApproachCells(int32_t x, int32_t y, int32_t reach, ObjectBase *building,
                                                        int32_t *best, uint32_t *outPos)
{
    const bool improved = game::roles::CWarriorBehavior::RateApproachCells(x, y, reach, building, best, outPos);
    S4R_NO_TAIL_JUMP();
    return improved ? 1 : 0;
}
