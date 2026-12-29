/* PriestSpellCast_Goods.cpp - the priest spells that act on goods, buildings and animals (entries of the spell table at
   0x5D79C8, see PriestSpellCast.hpp): 0x4B4EE0, 0x4B5180, 0x4B5BA0, 0x4B5D70, 0x4B67C0, 0x4B6950 and 0x4B6A40 */
#include "config/MagicConfigTables.hpp"
#include "s4.h"
#include "game/roles/settlers/CPriestRole.hpp"
#include "game/roles/settlers/PriestSpellCast.hpp"
#include "game/roles/IPileRole.hpp"
#include "game/roles/buildings/CManakopterHallRole.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/objects/CPile.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/simulation/CLogic.hpp"
#include "game/simulation/CPileManager.hpp"
#include "game/simulation/NearbyObjectIterator.hpp"
#include "game/animals/CAnimalManager.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "game/movement/WalkTables.hpp"
#include "game/map/HexDistance.hpp"
#include "game/map/Landscape.hpp"
#include "game/ai/AIMaskTables.hpp"
#include "config/TStaticConfigIntArray.hpp"
#include "game/CEffects.hpp"
#include "game/CGameType.hpp"
#include "game/RaceKind.hpp"
#include "game/RttiTypes.hpp"
#include "msvc6_runtime.hpp"
#include "game/roles/buildings/CMineRole.hpp"
#include "game/roles/buildings/CMilitaryBuildingRole.hpp"
#include "game/roles/buildings/CCastleRole.hpp"

using game::simulation::CObjectList;
using game::simulation::CPile;
using game::simulation::ObjectFlags;
using game::simulation::ObjectKind;

/* goods: 1 .. kGoodEnd - 1 are valid */
#define GOOD_END             0x2B
/* the pile role kind of the created piles */
#define SPELL_PILE_ROLE      3
/* the building type of the manakopter hall */
#define BUILDING_MANAKOPTER_HALL 0x50

#define SPELL_EFFECT_PRESENT       0x18
#define SPELL_EFFECT_CONVERT_GOOD  0x1B
#define SPELL_EFFECT_STRIKE        0x17
#define SPELL_EFFECT_TELEPORT_PILE 0x66 /* with the area effect 0x3F */
#define SPELL_EFFECT_MINE          0x6A /* with the area effect 0x3B */
#define SPELL_EFFECT_SHIELD        0x68 /* with the area effect 0x62 */

namespace game {
namespace roles {
namespace settlers {

namespace {

/* original member functions of building roles that are not rebuilt: CMineRole 0x435980 (thiscall, no argument; ret 0: fills
   the mine's first pile up to eight) and CMilitaryBuildingRole 0x434860 (thiscall, one argument: the time; ret 4) */
const uint32_t kMineFillPileAddress = 0x00435980u;
const uint32_t kMilitaryShieldAddress = 0x00434860u;

}

int32_t PriestSpellCast::CreatePresents()
{
    const config::TStaticConfigIntArray<8> *chances = PresentChances()[race];
    const config::TStaticConfigIntArray<8> *goods = PresentGoods()[race];
    const config::TStaticConfigIntArray<8> *amounts = PresentAmounts()[race];
    const game::map::Landscape land = game::map::Landscape::Get();

    int32_t created = 0;
    ForEachCell(x, y, static_cast<uint32_t>(tableValue), [&](int32_t cellX, int32_t cellY, int32_t cell) {
        if ((land.CellFlags()[cell] & 0x33) != 0 || land.CellWords()[cell] != 0 || land.ObjectStore()[cell] != 0)
            return true;
        const engine::CellKind kind = land.KindAt(static_cast<uint32_t>(cell));
        if (!engine::IsInGroup(kind, engine::CellKind::Grass) && !engine::IsInGroup(kind, engine::CellKind::Desert) &&
            !engine::IsInGroup(kind, engine::CellKind::Mud))
            return true;
        for (int32_t n = 0; n < 6; ++n) {
            const uint32_t neighbour = land.ObjectStore()[game::movement::WalkTables::NearOffsets()[n] + cell];
            if (neighbour != 0 && CPile::IdIfPile(neighbour) != 0)
                return true;
        }

        /* the chances are running sums; the last one is the total */
        const int32_t total = chances->m_values[7];
        int32_t pick = 0;
        if (total > 0)
            pick = static_cast<int32_t>((game::CGameType::Running().NextRandom() >> 16) % static_cast<uint32_t>(total));
        int32_t entry = 0;
        while (entry < 8 && pick >= chances->m_values[entry])
            ++entry;
        /* an entry of 8 (no chance above the pick) reads past the arrays, as the original */
        const int32_t *goodValues = goods->m_values;
        const int32_t *amountValues = amounts->m_values;
        const int32_t good = goodValues[entry];
        if (good <= 0 || good >= GOOD_END)
            return true;
        const int32_t most = amountValues[entry];
        int32_t count = 1;
        if (most > 1) {
            const uint32_t spread = static_cast<uint32_t>((most + 2) >> 1);
            count = most - static_cast<int32_t>((game::CGameType::Running().NextRandom() >> 16) % spread);
            if (count > game::simulation::CPile::kCapacity)
                count = game::simulation::CPile::kCapacity;
        }

        const int pileId = game::simulation::CPileManager::Instance()->Create(cellX, cellY, static_cast<uint8_t>(good), count,
                                                                             SPELL_PILE_ROLE, 0, 0, 0, 0);
        if (pileId == 0)
            return true;
        CObjectList::Instance()[pileId]->AddFlag(ObjectFlags::Hidden);
        const int32_t variant = static_cast<int32_t>((game::CGameType::Running().NextRandom() >> 16) & 3);
        game::simulation::CLogic::Current()->effects->PlaceResourceEntry(SPELL_EFFECT_PRESENT, 0, cellX, cellY, variant, 0, 0);
        SendLogicMessage(1, variant + 4, static_cast<uint32_t>(pileId), 0, game::simulation::Bits(ObjectFlags::Hidden));
        return ++created < amount;
    });
    return created;
}

/* 0x4B73E0 (cdecl, three arguments: race, the out pointers of the source and the target good; ret 0). A race of 5 or more
   (unsigned) gives 0 for both. A value of GOOD_END or more (unsigned) becomes 0. */
void PriestSpellCast::GetConvertGoods(uint32_t race, int32_t *source, int32_t *target)
{
    int32_t src = 0;
    int32_t dst = 0;
    if (race < 5) {
        src = ::config::MagicConfigTables::Value(::config::MagicConfigTables::ConvertGoodSources, race);
        dst = ::config::MagicConfigTables::Value(::config::MagicConfigTables::ConvertGoodTargets, race);
        if (static_cast<uint32_t>(src) >= GOOD_END)
            src = 0;
        if (static_cast<uint32_t>(dst) >= GOOD_END)
            dst = 0;
    }
    *source = src;
    *target = dst;
}

int32_t PriestSpellCast::ConvertGoods()
{
    const uint32_t source = static_cast<uint32_t>(::config::MagicConfigTables::Value(::config::MagicConfigTables::ConvertGoodSources, race));
    const uint32_t target = static_cast<uint32_t>(::config::MagicConfigTables::Value(::config::MagicConfigTables::ConvertGoodTargets, race));
    if (source == 0 || source >= GOOD_END || target == 0 || target >= GOOD_END)
        return 0;
    /* the spell goes on while fewer than `least` goods are converted and no pile may take the sum above `most` */
    const int32_t least = amount < 10 ? 8 : amount - 2;
    const int32_t most = amount < 8 ? 10 : amount + 2;
    const game::map::Landscape land = game::map::Landscape::Get();

    int32_t converted = 0;
    ForEachCell(x, y, static_cast<uint32_t>(tableValue), [&](int32_t cellX, int32_t cellY, int32_t cell) {
        const uint32_t objectId = land.ObjectStore()[cell];
        if (objectId == 0)
            return true;
        const uint32_t pileId = CPile::IdIfPile(objectId);
        if (pileId == 0)
            return true;
        CPile *pile = static_cast<CPile *>(CObjectList::Instance()[pileId]);
        if (pile->GetPileKind() != source)
            return true;
        const int32_t sum = converted + static_cast<int32_t>(pile->GetAmountByte());
        if (sum > most)
            return true;
        if (pile->role->CallSlot18Query(pile, target) == 0)
            return true;
        const int32_t variant = static_cast<int32_t>((game::CGameType::Running().NextRandom() >> 16) & 3);
        game::simulation::CLogic::Current()->effects->PlaceResourceEntry(SPELL_EFFECT_CONVERT_GOOD, 0, cellX, cellY, variant, 0, 0);
        converted = sum;
        return converted < least;
    });
    return converted;
}

int32_t PriestSpellCast::SummonAnimals()
{
    const game::map::Landscape land = game::map::Landscape::Get();

    int32_t created = 0;
    ForEachCell(x, y, static_cast<uint32_t>(tableValue), [&](int32_t cellX, int32_t cellY, int32_t cell) {
        if (!engine::IsInGroup(land.KindAt(static_cast<uint32_t>(cell)), engine::CellKind::Grass) ||
            (land.CellFlags()[cell] & 1) != 0 || land.CellWords()[cell] != 0 || land.ObjectStore()[cell] != 0)
            return true;
        /* the 18 cells around must be blocked or free */
        for (int32_t n = 1; n <= 18; ++n) {
            const int32_t around = game::movement::WalkTables::RingOffsets()[n] + cell;
            if ((land.CellFlags()[around] & 1) == 0 && land.CellWords()[around] != 0)
                return true;
        }
        const int animalId = game::animals::CAnimalManager::Instance().PlaceAnimal(cellX, cellY, 5);
        if (animalId == 0)
            return true;
        CObjectList::Instance()[animalId]->AddFlag(ObjectFlags::Hidden);
        SendLogicMessage(1, (created & 7) + 4, static_cast<uint32_t>(animalId), 0, game::simulation::Bits(ObjectFlags::Hidden));
        return ++created < amount;
    });
    return created;
}

int32_t PriestSpellCast::StrikeBuilding()
{
    const uint32_t enemies = game::ai::AIMaskTables::SearchMasks()[player];
    const game::map::Landscape land = game::map::Landscape::Get();

    int32_t result = 0;
    ForEachCell(x, y, static_cast<uint32_t>(tableValue), [&](int32_t cellX, int32_t cellY, int32_t cell) {
        const uint32_t buildingId = land.CellWords()[cell];
        const game::simulation::ObjectBase *building = CObjectList::Instance()[buildingId];
        if (building == nullptr || building->kind != ObjectKind::Building || !building->HasFlag(ObjectFlags::Bit25) ||
            building->Race() == game::RaceKind::DarkTribe)
            return true;
        /* the original ands the owner's number with the enemy mask (not the owner's bit with it) and tests the result for a
           value other than 0 */
        if ((building->Player() & enemies) == 0)
            return true;
        game::simulation::CLogic::Current()->effects->PlaceResourceEntry(SPELL_EFFECT_STRIKE, 0, cellX, cellY, 0, 0, 1);
        SendLogicMessage(2, 0x19, buildingId, 300, 0);
        result = 1;
        return false;
    });
    return result;
}

int32_t PriestSpellCast::TeleportPile()
{
    const game::map::Landscape land = game::map::Landscape::Get();
    const uint32_t objectId = land.ObjectStore()[land.Size() * y + x];
    const uint32_t pileId = objectId != 0 ? CPile::IdIfPile(objectId) : 0;

    game::simulation::ObjectBase *caster = CObjectList::Instance()[id];
    const game::simulation::ObjectBase *priest = caster != nullptr && caster->kind == ObjectKind::Settler ? caster : nullptr;
    /* no NULL check, as the original: a cast without a casting settler faults here */
    const unsigned casterPlayer = priest->Player();
    if (pileId == 0 || priest == nullptr)
        return 0;

    CPile *pile = static_cast<CPile *>(CObjectList::Instance()[pileId]);
    if (pile != nullptr && pile->kind != ObjectKind::Pile)
        pile = nullptr;
    const int good = static_cast<int>(pile->GetPileKind());
    const int reserved = pile->claimedItemCount;
    const int goodCount = static_cast<int>(pile->GetAmountByte()) - reserved;

    game::simulation::CLogic::Current()->effects->PlaceResourceEntry(SPELL_EFFECT_TELEPORT_PILE, 0x3F, x, y, 0, 0, 0);
    if (pile->HasFlag(ObjectFlags::Marked))
        return 0;
    const int distance = game::map::HexDistance(-pile->pos.X(), -pile->pos.Y());
    if (!pile->HasAvailable(distance, 1))
        return 0;
    pile->AddEntry(priest->id, goodCount, 2);
    pile->QueueStep(priest->id);

    const int hallId = game::buildings::CBuildingLists::Instance().FirstObject(static_cast<int>(casterPlayer),
                                                                              BUILDING_MANAKOPTER_HALL);
    if (hallId != 0) {
        const game::simulation::CBuilding *hall = static_cast<game::simulation::CBuilding *>(CObjectList::Instance()[hallId]);
        game::roles::RoleCast<game::roles::buildings::CManakopterHallRole>(hall->role)->OnGoodsTeleported(good, static_cast<uint32_t>(goodCount));
    }
    return 1;
}

int32_t PriestSpellCast::FillMinePiles()
{
    game::simulation::NearbyObjectIterator nearby;
    nearby.Start(x, y, tableValue);

    int32_t filled = 0;
    while (nearby.Next()) {
        const game::simulation::CBuilding *building = static_cast<game::simulation::CBuilding *>(nearby.object);
        if (building->Player() != static_cast<unsigned>(player))
            continue;
        game::roles::buildings::CMineRole *mine = game::roles::RoleCast<game::roles::buildings::CMineRole>(building->role);
        if (mine == nullptr)
            continue;
        const int32_t variant = static_cast<int32_t>((game::CGameType::Running().NextRandom() >> 16) & 7);
        game::simulation::CLogic::Current()->effects->PlaceResourceEntry(SPELL_EFFECT_MINE, 0x3B, building->pos.X(),
                                                                         building->pos.Y(), variant, 0, 0);
        using MineFillPileFn = void (CC_THISCALL *)(void *);
        reinterpret_cast<MineFillPileFn>(kMineFillPileAddress)(mine);
        ++filled;
    }
    return filled;
}

int32_t PriestSpellCast::ShieldMilitaryBuildings()
{
    game::simulation::NearbyObjectIterator nearby;
    nearby.Start(x, y, tableValue);

    int32_t shielded = 0;
    while (nearby.Next()) {
        const game::simulation::CBuilding *building = static_cast<game::simulation::CBuilding *>(nearby.object);
        if (building->Player() != static_cast<unsigned>(player))
            continue;
        /* a castle is a military building too */
        game::roles::buildings::CMilitaryBuildingRole *military =
            game::roles::RoleCast<game::roles::buildings::CMilitaryBuildingRole>(building->role);
        if (military == nullptr)
            military = game::roles::RoleCast<game::roles::buildings::CCastleRole>(building->role);
        if (military == nullptr)
            continue;
        game::simulation::CLogic::Current()->effects->PlaceResourceEntry(SPELL_EFFECT_SHIELD, 0x62, building->pos.X(),
                                                                         building->pos.Y(), 5, 0, 1);
        using MilitaryShieldFn = void (CC_THISCALL *)(void *, int32_t);
        reinterpret_cast<MilitaryShieldFn>(kMilitaryShieldAddress)(military, time);
        if (++shielded >= amount)
            break;
    }
    return shielded;
}

}
}
}

/* the hook entries (thiscall, no argument) */
CC_THISCALL int32_t S4R_PriestSpellCast_CreatePresents(game::roles::settlers::PriestSpellCast *self)
{
    const int32_t result = self->CreatePresents();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int32_t S4R_PriestSpellCast_ConvertGoods(game::roles::settlers::PriestSpellCast *self)
{
    const int32_t result = self->ConvertGoods();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int32_t S4R_PriestSpellCast_SummonAnimals(game::roles::settlers::PriestSpellCast *self)
{
    const int32_t result = self->SummonAnimals();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int32_t S4R_PriestSpellCast_StrikeBuilding(game::roles::settlers::PriestSpellCast *self)
{
    const int32_t result = self->StrikeBuilding();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int32_t S4R_PriestSpellCast_TeleportPile(game::roles::settlers::PriestSpellCast *self)
{
    const int32_t result = self->TeleportPile();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int32_t S4R_PriestSpellCast_FillMinePiles(game::roles::settlers::PriestSpellCast *self)
{
    const int32_t result = self->FillMinePiles();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int32_t S4R_PriestSpellCast_ShieldMilitaryBuildings(game::roles::settlers::PriestSpellCast *self)
{
    const int32_t result = self->ShieldMilitaryBuildings();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4B73E0 (cdecl, three arguments; ret 0). The original's last instruction loads the target pointer into eax, so the
   thunk returns it. */
int32_t *CC_CDECL S4R_PriestSpellCast_GetConvertGoods(uint32_t race, int32_t *source, int32_t *target)
{
    game::roles::settlers::PriestSpellCast::GetConvertGoods(race, source, target);
    S4R_NO_TAIL_JUMP();
    return target;
}
