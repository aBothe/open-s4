/* game/roles/settlers/CTowerSoldier.cpp - CTowerSoldier (CTowerSoldier.hpp): 0x45E820 (the default constructor, Construct), 0x45E8B0 (the stream constructor, Load) and
   0x45E880 (the scalar deleting destructor, ScalarDelete). Rebuilt here; the other functions of the class are not.

   The stream constructor's exception frame (handler 0x5B3C28) only restores the exception chain; the rebuilt code
   unwinds natively, and no destructor of a member needs to run (the object has no members with destructors).
   Checked: checkrets, the romans1 seed trace (identical with the two hooks left out), random-map.ps1. Not logged in
   any test run, so the functions are verified by reading and the gates only. 
 *   `CTowerSoldier` (RTTI, vtable 0x5C9A1C, derives from ISettlerRole; its own field is the dword at +0x30). The stream constructor Load
 *   (0x45E8B0): ISettlerRole::Load, the vtable, the version (unsigned) must be 1 else ThrowSettlerLoadError, then four bytes at +0x2C to
 *   +0x2F and the dword +0x30. The virtual slots: TypeId (slot 0, 0x45E870: the global 0x62C0C0), Slot7 (slot 7, 0x45E850: empty in the
 *   original), Kind (slot 18, 0x45E860: 0x16), Slot3 (slot 3, 0x45EA60: empty), Reset (slot 11, 0x45EA70), CreateWalk (slot 5, 0x45EA90,
 *   the same as CSlaveRole's), ReleaseStep (slot 9, 0x45EEA0, the same as CSlaveRole's), Release (slot 16, 0x45EEF0: the target object's
 *   role gets the settler's id through its slot 20; a target id without an object crashes, as the original does) and Slot17 (slot 17,
 *   0x45F580: copies a dword of the global object at 0xA32A04 into +0x30). Dump (slot 1, 0x45E990: the base dump, then " 1 ", the bytes
 *   +0x2C to +0x2F as ints and the dword +0x30 as unsigned). LogicStep (slot 10, 0x45EAC0: the cursor at +0x5C plus 8 goes to SetCursor;
 *   state 16 sets the task to byte +0x06, state 17 to 1).
 *   `FindNeighbourBuilding` (0x45F230, cdecl): the object of a neighbour cell of the position that belongs to another team, on a tile of
 *   the player's team or of no team (no map-edge check, kept). `FindRivalTarget` (0x45F320, cdecl, group and game::MapPosition; ret 0):
 *   no walkers of another group within 20 gives 0; else the nearest kind-3 flying entity of another team (FlyingEntityBuckets::FindNearest,
 *   sub 1, flag 0x2000000); else the first neighbour-ring cell within 20 that passes FindNeighbourBuilding.
 *   `FindWalkerTarget` (0x45EF60, thiscall, the settler and game::MapPosition; ret 8): the nearest walker cell of the owner (0x51D150,
 *   original, the boundary) sets word +0x22 (the id when its kind byte is 1) and the settler's byte +0x44 (HexSector).
 *   `ConvertEventIntoGoal` (0x45F030, virtual slot 14, thiscall, the settler and the event; ret 8): the event id minus 7 selects one of
 *   three cases or the default through the byte table at 0x45F21C (events 7 and 9: the goal of the settler's kind; event 15:
 *   FindWalkerTarget, the report, the walk goal; event 25: the report and the role byte +4 = 0x1B; others: the log and
 *   RegisterForLogicUpdate(1) unless state bit 29 is set). The shared tail calls the dispatcher's slot 11 at 0x65F01C and clears word +0x20.
 *   `Slot6` (0x45EB00, virtual slot 6, thiscall, the settler; ret 4) and its helper `NotifyTargetRole` (0x45EF30, thiscall; ret 4): a state
 *   machine on the role's state. State 16 with a target (word +0x22, flag 0x2000000) sends the building-table value to the target's virtual
 *   slot 7, calls AlertSlots::Add for a target of the local player, and stores the tick in +0x30; states 16 and 17 then switch on the byte
 *   +0x2D (0 nothing, 1 a neighbour building or else the rival case, 2 the rival case, 3 the neighbour building with the delay, else the
 *   default). The default sends the settler its own goal, or for state 17 a random task from the generator at 0xA32A04 +0x4C.
 *   The tables are read at their addresses: the building table 0x68CFB0 (0x350-byte records), the goal table 0x72E148 (44 bytes per entry,
 *   the goal byte at 0x72E14B), the kind byte 0x72E0B4, the globals 0x7964F8 (4392 bytes per owner), 0x731E30, 0x731E40 and 0x731E50, and
 *   the sender at 0xA32A28 +0x24 whose virtual slot 6 gets six arguments (the callee is not named yet).
 *   `WalkOrNotify` (0x45F000, thiscall, the settler; ret 4): when FindWalkerTarget finds a walker cell for the settler's position, the
 *   virtual slot 9 (ReleaseStep) runs with the settler, else NotifyTargetRole.
 *   Bug of the original kept: the object at word +0x20 is read without a null check in the switch and in NotifyTargetRole.
 *   Checked: checkrets 0 mismatches; romans1 identical (6 of 6); random-map runs through (27 throw lines, as before). The functions were
 *   not logged in a test run: `WalkOrNotify` is not exercised by the test saves; the rest is verified by reading and the gates.
*/

#include "config/ConfigVariables.hpp"
#include "game/statistics/CStatistic.hpp"
#include "game/cheats/PlayerManacoptersFlag.hpp"
#include "game/map/TileRecord.hpp"
#include "game/objects/TypeByteTable.hpp"
#include "game/roles/SettlerTypeEntry.hpp"
#include "game/map/Landscape.hpp"
#include "s4.h"
#include "game/roles/ISettlerRole.hpp"
#include "game/roles/IBuildingRole.hpp"
#include "game/CGameClock.hpp"
#include "game/roles/settlers/CTowerSoldier.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/roles/buildings/BuildingTypeTable.hpp"
#include "game/ai/AIConstants.hpp"
#include "game/movement/CWalkingCells.hpp"
#include "game/simulation/FlyingEntityBuckets.hpp"
#include "game/map/HexDistance.hpp"
#include "game/roles/GoalTable.hpp"
#include "game/simulation/CSettlers.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/AlertSlots.hpp"
#include "game/CGameType.hpp"
#include "game/objects/MovingEntity.hpp"
#include "game/EntityAction.hpp"
#include "game/tasks/EntityTaskList.hpp"
#include "game/ai/AIMapCells.hpp"
#include "game/movement/CWalking.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/simulation/CLogic.hpp"
#include "game/ai/CAIMain.hpp"
#include "game/CPlayerManager.hpp"
#include "game/roles/SettlerTables.hpp"

using game::simulation::ObjectFlags;
using game::simulation::ClassValue;

using game::simulation::CObjectList;

/* the vtable the stream constructor stores after the base load */
#define TOWER_SOLDIER_VTABLE   0x005C9A1Cu
/* the vtable the base destructor 0x45E8A0 stores (ISettlerRole) */
#define ISETTLER_BASE_VTABLE   0x005C67A8u

namespace game {
namespace roles {
namespace settlers {

/* 0x45E8B0 (thiscall, one argument: the stream; ret 4; returns this) */
CTowerSoldier &CTowerSoldier::Load(msvc6::IStream &stream)
{
    ISettlerRole::Load(stream);
    *reinterpret_cast<uintptr_t *>(this) = TOWER_SOLDIER_VTABLE;

    unsigned version = 0;
    stream >> &version;
    if (version != 1)
        ThrowSettlerLoadError();

    byte2C = ReadByteField(stream);
    byte2D = ReadByteField(stream);
    byte2E = ReadByteField(stream);
    byte2F = ReadByteField(stream);
    stream >> &lastEventTick;
    return *this;
}

/* 0x45E880 (thiscall, one argument: the flags; ret 4; returns this) */
CTowerSoldier *CTowerSoldier::ScalarDelete(unsigned flags)
{
    *reinterpret_cast<uintptr_t *>(this) = ISETTLER_BASE_VTABLE;
    if (flags & 1)
        game_delete(this);
    return this;
}

/* 0x45E820 (thiscall, no arguments; ret 0; returns this): the default constructor. The base constructor runs first, then
   the vtable of the class; the bytes +0x2C to +0x2F and the dword +0x30 become 0. */
CTowerSoldier *CTowerSoldier::Construct()
{
    ISettlerRole::Construct();
    *reinterpret_cast<uintptr_t *>(this) = TOWER_SOLDIER_VTABLE;
    byte2C = 0;
    byte2D = 0;
    byte2E = 0;
    byte2F = 0;
    lastEventTick = 0;
    return this;
}

/* 0x45F540 (thiscall, three arguments: the index (byte), the mode (dword) and the flag (byte); ret 0xC). The stores come in the
   order of the listing: +0x2C, +0x2D (the low byte of the mode), +0x2E; then the mode is compared with 3 (dword compare). Other
   modes: lastEventTick = 0 and eax = the mode. Mode 3: lastEventTick = the clock's tick and eax = the clock object's pointer (the global
   0xA32A04). No EH frame. */
uint32_t CTowerSoldier::SetAssignment(uint8_t index, uint32_t mode, uint8_t flag)
{
    byte2C = index;
    byte2D = static_cast<uint8_t>(mode);
    byte2E = flag;
    if (mode != 3) {
        lastEventTick = 0;
        return mode;
    }
    lastEventTick = static_cast<uint32_t>(game::CGameClock::Instance().GetTick());
    return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&game::CGameClock::Instance()));
}

/* the type id global of the class (0x62C0C0; nothing in this tree writes it) */

/* 0x45E870 (virtual slot 0; thiscall; ret 0) */
int CTowerSoldier::TypeId()
{
    return CTowerSoldier::GlobalTypeId();
}

/* 0x45E850 (virtual slot 7; thiscall, one argument; ret 4): the original is a bare return */
void CTowerSoldier::Slot7(game::simulation::ObjectBase *target)
{
    (void)target;
}

/* 0x45E860 (virtual slot 18; thiscall; ret 0) */
game::roles::SettlerRoleId CTowerSoldier::Kind()
{
    return game::roles::SettlerRoleId::TOWER_SOLDIER;
}

/* 0x45EA60 (virtual slot 3; thiscall, one argument; ret 4): the original is a bare return */
void CTowerSoldier::Slot3(game::simulation::ObjectBase *settler)
{
    (void)settler;
}

/* 0x45EA70 (virtual slot 11; thiscall, one argument; ret 4) */
void CTowerSoldier::Reset(game::simulation::ObjectBase *settler)
{
    settlerId = settler->id;
    MovingOf(settler).action = game::EntityAction::InPlace;
    byte2C = 0;
    byte2D = 0;
    byte2E = 0;
}

/* 0x45EEF0 (virtual slot 16; thiscall, two arguments; ret 8; returns false) */
uint8_t CTowerSoldier::Release(game::simulation::ObjectBase *settler, int value)
{
    (void)value;
    if (targetId != 0) {
        game::simulation::ObjectBase *target = CObjectList::Instance()[targetId];
        game::roles::IBuildingRole *role = static_cast<game::simulation::CBuilding *>(target)->role;
        role->CallInit(static_cast<int>(settler->id));
        targetId = 0;
    }
    return 0;
}

namespace {

/* the neighbour offsets of the ring (dx, dy bytes, four bytes per pair) at 0x66E6EC */
inline const int8_t &NeighbourOffsetDx(uint32_t index) { return *reinterpret_cast<const int8_t *>(0x0066E6ECu + 4u * index); }
inline const int8_t &NeighbourOffsetDy(uint32_t index) { return *reinterpret_cast<const int8_t *>(0x0066E6EDu + 4u * index); }
/* the goal byte of a goal index (44 bytes per entry, the byte at +3) in the goal table at 0x72E148 */
inline const uint8_t &GoalTableByte(uint32_t goalIndex) { return game::roles::SettlerTables::Instance().entries[goalIndex].towerGoal; }
/* the dword global at 0x731E30 that the neighbour case adds the goal byte to (its name is not known) */
/* the dword at 0x731E30 added to the settler's goal byte to form byte2F (its meaning is not known) */
inline const uint32_t &GoalIndexBase() { return reinterpret_cast<const uint32_t &>(::config::ConfigVariables::Value(::config::ConfigVariable::LOGIC_TowerStoneThrowerExtraDmg)); }
/* the dword of a player's block at 0x7964F8 (4392 bytes per owner) */
inline const uint32_t &OwnerBlockDword(uint32_t owner) { return game::statistics::CStatistic::DamageScaleAt(4392u * owner); }

}

/* 0x45F230 (cdecl; two arguments: the player index, the position (x in the low word, y in the high word, signed); ret: the
   id of the object found, or 0). The six neighbours of the position are tried in order (the offsets at 0x66E6F0, dx then dy
   as int8). A neighbour is skipped when the cell's flags have bit 0 set (blocked), when its object id is 0, when the
   object's low nibble at +0x14 is 0, when the object's team (its owner's team in 0x8076DC) equals the player's team, or
   when the object's type bits (+0x14 and 0x3020000) are not 0x2020000. A neighbour is taken when the tile record of its
   cell (the tile index word at 0x9A4124, the owning player of its TileRecord) belongs to the
   player's team or to no team. Bug of the original kept: no map-edge check, and an object id without an object (a null
   object) is read. */
int FindNeighbourBuilding(int player, uint32_t pos)
{
    const int x = static_cast<int>(pos & 0xFFFF);
    const int y = static_cast<int>(static_cast<int16_t>(pos >> 16));
    const uint32_t playerTeam = static_cast<uint32_t>(game::CPlayerManager::Team(player));
    const uint8_t *flags = game::map::Landscape::Get().CellFlags();
    const uint16_t *cellIds = ::game::map::Landscape::Get().CellWords();
    const uint16_t *cellTiles = game::map::Landscape::Get().TerritoryIndex();
    const int width = game::map::Landscape::Get().Size();

    for (int i = 0; i < 6; ++i) {
        const int dx = game::movement::WalkTables::Spiral()[4 * (i + 1)];
        const int dy = game::movement::WalkTables::Spiral()[4 * (i + 1) + 1];
        const int cell = x + (y + dy) * width + dx;
        if (flags[cell] & 1)
            continue;
        const uint16_t id = cellIds[cell];
        if (id == 0)
            continue;
        const game::simulation::ObjectBase *object = CObjectList::Instance()[id];
        if (object->FlagClass() == game::simulation::ObjectClass::Civilian)
            continue;
        const uint32_t owner = object->Player();
        if (static_cast<uint32_t>(game::CPlayerManager::Team(owner)) == playerTeam)
            continue;
        if (object->HasNoFlag(ObjectFlags::Bit17) || object->HasNoFlag(ObjectFlags::Bit25) || object->HasFlag(ObjectFlags::UnderConstruction))
            continue;
        const uint32_t tile = cellTiles[cell];
        const uint32_t recordOwner = ::game::map::TileRecord::At(tile).OwningPlayer();
        const uint32_t recordTeam = static_cast<uint32_t>(game::CPlayerManager::Team(recordOwner));
        if (recordTeam == playerTeam || recordTeam == 0)
            return id;
    }
    return 0;
}

/* 0x45F320 (cdecl, two arguments: the group, the position; ret 0). Three searches, in this order:
   1. When no block within 20 holds walkers of another group (CWalkingCells::HasOtherGroupNear), the result is 0.
   2. The nearest flying entity within 20 among the players of kind 3 (the record's dword at +0; the 1-based 0x30-byte
      records at 0x7D19E4 with the count 0x7D207C) of another team than the group's: the bucket (player, sub 1) of
      FlyingEntityBuckets, the entity must have the flag 0x2000000 (at +0x14). Ties keep the first one found.
   3. Otherwise the first cell of the ring of offsets (the neighbour table at 0x66E6EC + 4n, n from the low word of the dword at
      0x66E5C0 to the word at 0x66E60E) within hex distance 20 that passes the test of FindNeighbourBuilding with the group's team
      (blocked cells, the object of another team, the type bits 0x2020000, not 0x8000000, the tile of the team or none).
   Returns the object id, or 0. The name is a guess from the use. Kept: no map-edge check; the object table is read
   without a null check (as the original). */
int FindRivalTarget(int group, map::MapPosition pos)
{
    const int x = pos.X();
    const int y = pos.Y();
    if (!game::movement::CWalkingCells::HasOtherGroupNear(x, y, 20, group))
        return 0;

    const uint32_t value = static_cast<uint32_t>(game::CPlayerManager::Team(group));
    const int count = game::CPlayerManager::NumPlayers();
    int bestId = -1;
    int bestDistance = 20;
    for (int player = 1; player <= count; ++player) {
#if S4R_PLAYER_MANACOPTERS
        /* not in the original: it looks at Dark Tribe players only; others fly only the cheat's manacopters */
#else
        const int kind = game::CPlayerManager::Info(player).race;
        if (kind != 3)
            continue;
#endif
        if (static_cast<uint32_t>(game::CPlayerManager::Team(player)) == value)
            continue;
        const int id = game::simulation::FlyingEntityBuckets::Instance().FindNearest(player, 1, x, y, 0);
        if (id == 0)
            continue;
        const game::simulation::ObjectBase *object = CObjectList::Instance()[id];
        if (object->HasNoFlag(ObjectFlags::Bit25))
            continue;
        const map::MapPosition objPos = object->pos;
        const int objX = objPos.X();
        const int objY = objPos.Y();
        const int distance = game::map::HexDistance(objX - x, objY - y);
        if (distance < bestDistance) {
            bestDistance = distance;
            bestId = id;
        }
    }
    if (bestId != -1)
        return bestId;

    const uint32_t first = game::roles::settlers::CTowerSoldier::RivalFirstWord() & 0xFFFF;
    const uint32_t last = game::roles::settlers::CTowerSoldier::RivalLastWord();
    if (first > last)
        return 0;
    const int width = game::map::Landscape::Get().Size();
    const uint8_t *flags = game::map::Landscape::Get().CellFlags();
    const uint16_t *cellIds = ::game::map::Landscape::Get().CellWords();
    const uint16_t *cellTiles = game::map::Landscape::Get().TerritoryIndex();
    for (uint32_t n = first; n <= last; ++n) {
        const int dx = NeighbourOffsetDx(n);
        const int dy = NeighbourOffsetDy(n);
        if (game::map::HexDistance(dx, dy) > 20)
            continue;
        const int cell = (x + dx) + (y + dy) * width;
        if (flags[cell] & 1)
            continue;
        const uint16_t id = cellIds[cell];
        if (id == 0)
            continue;
        const game::simulation::ObjectBase *object = CObjectList::Instance()[id];
        if (object->FlagClass() == game::simulation::ObjectClass::Civilian)
            continue;
        const uint32_t owner = object->Player();
        if (static_cast<uint32_t>(game::CPlayerManager::Team(owner)) == value)
            continue;
        if (object->HasNoFlag(ObjectFlags::Bit17) || object->HasNoFlag(ObjectFlags::Bit25) || object->HasFlag(ObjectFlags::UnderConstruction))
            continue;
        if (object->HasFlag(ObjectFlags::Bit27))
            continue;
        const uint32_t tile = cellTiles[cell];
        const uint32_t recordOwner = ::game::map::TileRecord::At(tile).OwningPlayer();
        const uint32_t recordTeam = static_cast<uint32_t>(game::CPlayerManager::Team(recordOwner));
        if (recordTeam == value || recordTeam == 0)
            return id;
    }
    return 0;
}

/* 0x402D70 (cdecl, the id; ret 0): the id when the object's kind byte (+0x0A) is 1, else 0 */
static int IdWhenKindOne(int id)
{
    const game::simulation::ObjectBase *object = CObjectList::Instance()[id];
    if (object != nullptr && object->kind == game::simulation::ObjectKind::Settler)
        return id;
    return 0;
}

/* 0x45EF60 (thiscall, the settler and its position; ret 8). See the header. */
bool CTowerSoldier::FindWalkerTarget(game::simulation::ObjectBase *settler, game::map::MapPosition pos)
{
    const int owner = MovingOf(settler).Player();
    /* the packed cell position of the nearest walker cell (x, y, radius 3, owner), or -1 */
    const int found = S4R_AIMapCell_SearchTable807724_51D150(pos.X(), pos.Y(), 3, owner);
    if (found == -1)
        return false;

    const game::map::MapPosition cell(found);
    const int cx = cell.X();
    const int cy = cell.Y();
    const uint16_t id = ::game::map::Landscape::Get().CellWords()[cy * game::map::Landscape::Get().Size() + cx];
    taskObjectId = static_cast<uint16_t>(id > 0 ? IdWhenKindOne(id) : 0);

    const game::map::MapPosition from(static_cast<int>(MovingOf(settler).pos));
    MovingOf(settler).heading = static_cast<game::map::Heading>(game::map::HexSector(cx - from.X(), cy - from.Y()));
    return true;
}

/* the case table at 0x45F21C: the case of event (id - 7); 0 = events 7 and 9, 1 = event 15, 2 = event 25, 3 = the default */
static const uint8_t kEventCase[19] = {0, 3, 0, 3, 3, 3, 3, 3, 1, 3, 3, 3, 3, 3, 3, 3, 3, 3, 2};

/* the goal of the settler for (kind, word) (GoalTable::Lookup, the goal object at ROLE_GOAL_OBJECT) and the settler's
   virtual slot 28 with it (the original's call, thiscall with two arguments) */
static void SendGoalToSettler(game::simulation::ObjectBase *settler, game::RaceKind kind, int word)
{
    const int goal = game::roles::GoalTable::Lookup(game::roles::GoalTable::Current(), kind, word);
    settler->CallSetGoal(goal, word);
}

/* 0x45F030 (virtual slot 14). See the header. The three cases and the default; the tail (0x45F0D3) is shared by the
   first and the third case. */
void CTowerSoldier::ConvertEventIntoGoal(game::simulation::ObjectBase *settler, const uint8_t *event)
{
    const uint32_t id = *reinterpret_cast<const uint32_t *>(event + 4);
    const uint32_t index = id - 7;
    const uint8_t kind = index <= 0x12 ? kEventCase[index] : 3;

    if (kind == 0) {
        /* events 7 and 9: the role must have a target (word +0x20 non-zero) */
        if (targetId == 0)
            return;
        MovingOf(settler).RemoveFlag(ObjectFlags::Held);
        MovingOf(settler).AddFlag(ObjectFlags::SettlerGoal);
        const uint16_t wordC = MovingOf(settler).type;
        SendGoalToSettler(settler, MovingOf(settler).Race(), wordC);
    } else if (kind == 1) {
        /* event 15: a walker cell for the event's position; the settler walks there */
        const game::map::MapPosition pos(*reinterpret_cast<const int *>(event + 0x10));
        if (!FindWalkerTarget(settler, pos))
            return;
        game::simulation::CSettlers::Instance().Report(settler->id, pos.X(), pos.Y());
        S4R_CWalking_Reregister(reinterpret_cast<game::movement::CWalking *>(settler));
        MovingOf(settler).RemoveFlag(ObjectFlags::ClassMask | ObjectFlags::Held);
        MovingOf(settler).AddFlag(ClassValue(game::simulation::ObjectClass::Garrison) | ObjectFlags::Visible | ObjectFlags::Bit16);

        const game::RaceKind race = MovingOf(settler).Race();
        const uint32_t typeIndex = MovingOf(settler).type + 70u * static_cast<uint32_t>(race);
        const game::roles::SettlerTypeEntry &entry = game::roles::SettlerTypeEntry::At(typeIndex);
        const uint8_t *table = entry.WordTable();
        const uint16_t goalWord = *reinterpret_cast<const uint16_t *>(table + 2);
        SendGoalToSettler(settler, race, goalWord);

        /* the direction to the target object (word +0x22) */
        const game::map::MapPosition target = CObjectList::Instance()[taskObjectId]->pos;
        const game::map::MapPosition from(static_cast<int>(MovingOf(settler).pos));
        MovingOf(settler).heading = static_cast<game::map::Heading>(game::map::HexSector(target.X() - from.X(), target.Y() - from.Y()));
        return;
    } else if (kind == 2) {
        /* event 25: the walker report for the event's position */
        const game::map::MapPosition pos(*reinterpret_cast<const int *>(event + 0x10));
        game::simulation::CSettlers::Instance().Report(settler->id, pos.X(), pos.Y());
        S4R_CWalking_Reregister(reinterpret_cast<game::movement::CWalking *>(settler));
        MovingOf(settler).RemoveFlag(ObjectFlags::Held);
        MovingOf(settler).AddFlag(ObjectFlags::Visible | ObjectFlags::SettlerGoal);
        this->state = 0x1B;
    } else {
        /* other events: nothing when the settler's state bit 29 is set; otherwise the log and the settler's task 1 */
        if (settler->HasFlag(ObjectFlags::EventHandled))
            return;
        S4R_Trace("ConvertEventIntoGoal SoldierRole - unknown event %u", static_cast<int>(id));
        settler->RegisterForLogicUpdate(1);
        return;
    }

    /* the common tail (0x45F0D3): the dispatcher's virtual slot 11 with the event 0x15, the owner, the settler's word +8
       and the role's word +0x20; then the role's word +0x20 is cleared */
    game::ai::CAIMain *dispatcher = game::ai::CAIMain::Current();
    dispatcher->CallEvent(0x15, static_cast<int32_t>(MovingOf(settler).Player()), static_cast<int32_t>(settler->id),
                          static_cast<int32_t>(targetId));
    targetId = 0;
}

/* 0x45EAC0 (virtual slot 10; thiscall, one argument: the settler; ret 4): the cursor at +0x5C plus 8 goes to SetCursor.
   Then the state +0x04 selects: 16 sets the settler's task to the role's byte +0x06, 17 sets it to 1; other states do
   nothing. */
void CTowerSoldier::LogicStep(game::simulation::ObjectBase *settler)
{
    SetCursor(settler, MovingOf(settler).task->record);

    switch (state) {
    case 16:
        settler->RegisterForLogicUpdate(duration);
        break;
    case 17:
        settler->RegisterForLogicUpdate(1);
        break;
    default:
        break;
    }
}

/* 0x45F580 (virtual slot 17; thiscall, one argument; ret 4) */
void CTowerSoldier::Slot17(int unused)
{
    (void)unused;
    lastEventTick = static_cast<uint32_t>(game::CGameClock::Instance().GetTick());
}

/* 0x45EEA0 (virtual slot 9; thiscall, one argument; ret 4). The same as CSlaveRole::ReleaseStep. */
void CTowerSoldier::ReleaseStep(game::simulation::ObjectBase *settler)
{
    game::simulation::MovingEntity &mover = MovingOf(settler);
    mover.task = mover.task->next;
    game::tasks::EntityTaskList *record = mover.taskList;
    game::tasks::EntityTaskNode *next = record->sentinel;
    if (mover.task == next)
        mover.task = (record != 0) ? next->next : 0;
    ISettlerRole::LogicStep(settler);
}

/* 0x45EA90 (virtual slot 5; thiscall, one argument; ret 4; returns the walk). The same as CSlaveRole::CreateWalk. */
game::movement::CWalking *CTowerSoldier::CreateWalk(game::simulation::ObjectBase *settler)
{
    const int kind = (uint8_t)settler->Player();
    game::movement::CWalking *walk = game::movement::CWalking::Create(0, kind);
    walk->SetPosition(-1, 0);
    return walk;
}

/* 0x45EF30 (thiscall, one argument: the settler; ret 4). See the header. */
void CTowerSoldier::NotifyTargetRole(game::simulation::ObjectBase *settler)
{
    taskObjectId = 0;
    game::simulation::ObjectBase *object = CObjectList::Instance()[targetId];
    void *role = static_cast<game::simulation::MovingEntity *>(object)->taskList;
    const uint16_t settlerWord8 = settler->id;
    ((void(CC_THISCALL *)(void *, void *, unsigned))VFUNC(role, 19))(role, object, settlerWord8);
}

/* 0x45F000 (thiscall, one argument: the settler; ret 4). See the header. */
void CTowerSoldier::WalkOrNotify(game::simulation::ObjectBase *settler)
{
    const game::map::MapPosition pos(static_cast<int>(MovingOf(settler).pos));
    if (FindWalkerTarget(settler, pos))
        ISettlerRole::ReleaseStep(settler);
    else
        NotifyTargetRole(settler);
}

/* the packed position's x (the low word, unsigned) and y (the high word, signed), as the original reads them */
static int PosX(uint32_t pos) { return static_cast<int>(pos & 0xFFFF); }
static int PosY(uint32_t pos) { return static_cast<int16_t>(pos >> 16); }

/* the goal index of a settler: k = wordC + 70 * the low nibble of its +0x20; the goal byte is at 0x72E14B + 44 k */
static uint32_t SettlerGoalIndex(const game::simulation::ObjectBase *s)
{
    return s->type + 70u * static_cast<unsigned>(s->Race());
}

static uint8_t SettlerGoalByte(const game::simulation::ObjectBase *s)
{
    return GoalTableByte(SettlerGoalIndex(s));
}

/* the sender block of the state machine (0x45EC3C; 0x45ED4D): the building-table values for the target's and the settler's
   types go to the sender's virtual slot 6 with the kind, the settler's position and the target's position */
static void SendToSender(CTowerSoldier &self, game::simulation::ObjectBase *settler, game::simulation::ObjectBase *object, int kind)
{
    const uint32_t raceIndex = static_cast<unsigned>(ISettlerRole::MovingOf(settler).Race());
    const uint32_t buildingTypeIndex = object->type + 83u * raceIndex;
    const uint32_t assignmentIndex = self.byte2C;
    /* the building-type table: 0x350-byte records, the index buildingTypeIndex */
    const uint8_t *buildingTypeEntry = game::roles::buildings::BuildingTypeEntry(buildingTypeIndex);
    const uint32_t valueA = *reinterpret_cast<const uint32_t *>(buildingTypeEntry + 4 * (3 * assignmentIndex + 57));
    const uint32_t valueB = *reinterpret_cast<const uint32_t *>(buildingTypeEntry + 4 * (3 * assignmentIndex) + 0xE0);

    void *logic = game::simulation::CLogic::Current();
    void *sender = *reinterpret_cast<void **>(static_cast<uint8_t *>(logic) + 0x24);
    const uint32_t settlerPos = static_cast<uint32_t>(static_cast<int>(ISettlerRole::MovingOf(settler).pos));
    const uint32_t targetPos = static_cast<uint32_t>(static_cast<int>(CObjectList::Instance()[self.taskObjectId]->pos));
    ((void(CC_THISCALL *)(void *, int, uint32_t, uint32_t, int, uint32_t, uint32_t))VFUNC(sender, 6))(
        sender, kind, settlerPos, targetPos, 0xF, valueB, valueA);
}

/* the neighbour case (0x45EBD3): the building found (nb > 0) takes the goal of the settler's kind; the settler's
   direction byte takes the role's byte +0x2E; then the walker's goal (index 2) and, for the settler's state 3, the sender block */
static void CaseNeighbour(CTowerSoldier &self, game::simulation::ObjectBase *settler, game::simulation::ObjectBase *object, int found)
{
    const uint8_t settlerGoalByte = SettlerGoalByte(settler);
    self.taskObjectId = static_cast<uint16_t>(found);
    self.byte2F = static_cast<uint8_t>(GoalIndexBase() + settlerGoalByte);
    ISettlerRole::MovingOf(settler).heading = static_cast<game::map::Heading>(self.byte2E);
    game::roles::GoalTable::SendIndexed(settler, 2);
    if (ISettlerRole::MovingOf(settler).FlagClass() == game::simulation::ObjectClass::Bowman)
        SendToSender(self, settler, object, 5);
    (void)object;
}

/* the default (0x45EE27): the role's word +0x22 and the settler's direction byte (the role's byte +0x2E) are cleared, then
   a random task (state 17, drawn from the running game's generator) or the
   settler's own goal */
static void DefaultTask(CTowerSoldier &self, game::simulation::ObjectBase *settler)
{
    ISettlerRole::MovingOf(settler).heading = static_cast<game::map::Heading>(self.byte2E);
    self.taskObjectId = 0;
    if (self.state != 0x11) {
        game::roles::GoalTable::SendOwnGoal(settler);
        return;
    }
    const uint32_t draw = game::CGameType::Running().random.Next() & 3;
    const int logicUpdateValue = 4 + (self.byte2D != 3 ? 0x1B : 0) - static_cast<int>(draw);
    settler->RegisterForLogicUpdate(logicUpdateValue);
}

/* the rival case (0x45ECAB): the rival target of the settler's owner group at the settler's position; a target (word +0x22)
   takes the goal, the direction and, when the settler's state is 3, the sender block; without one, the default */
static void AttachFound(CTowerSoldier &self, game::simulation::ObjectBase *settler, game::simulation::ObjectBase *object,
                        int found, const int &goalBase, bool flag);

static void CaseRival(CTowerSoldier &self, game::simulation::ObjectBase *settler, game::simulation::ObjectBase *object)
{
    const int rival = FindRivalTarget(ISettlerRole::MovingOf(settler).Player(), game::map::MapPosition(static_cast<int>(static_cast<uint32_t>(static_cast<int>(ISettlerRole::MovingOf(settler).pos)))));
    if (rival <= 0) {
        DefaultTask(self, settler);
        return;
    }
    AttachFound(self, settler, object, rival, ::config::ConfigVariables::Value(::config::ConfigVariable::LOGIC_TowerBowmanExtraDmg), false);
}

/* the found object (0x45ECCE, shared by the rival and the neighbour-with-delay cases): the goal byte and the direction
   (HexDirection of the target minus the settler), then the goal (index 3 when the flag is set, else index 1 and, for the
   settler's state 3, the sender block) */
static void AttachFound(CTowerSoldier &self, game::simulation::ObjectBase *settler, game::simulation::ObjectBase *object,
                        int found, const int &goalBase, bool flag)
{
    const uint8_t cl = SettlerGoalByte(settler);
    self.taskObjectId = static_cast<uint16_t>(found);
    self.byte2F = static_cast<uint8_t>(goalBase + cl);

    const uint32_t settlerPos = static_cast<uint32_t>(static_cast<int>(ISettlerRole::MovingOf(settler).pos));
    const uint32_t targetPos = static_cast<uint32_t>(static_cast<int>(CObjectList::Instance()[found]->pos));
    ISettlerRole::MovingOf(settler).heading = game::map::HexDirection(PosX(targetPos) - PosX(settlerPos), PosY(targetPos) - PosY(settlerPos));

    if (flag) {
        game::roles::GoalTable::SendIndexed(settler, 3);
        return;
    }
    game::roles::GoalTable::SendIndexed(settler, 1);
    if (ISettlerRole::MovingOf(settler).FlagClass() == game::simulation::ObjectClass::Bowman)
        SendToSender(self, settler, object, 0);
    (void)object;
}

/* the third case (0x45EDBC): a neighbour building (the team table entry 0x731E50); the flag is set when the settler's
   kind byte at 0x72E0B4 is 3; without a building, the tick delay (lastEventTick + 45) decides between the default and the
   notification of the role */
static void CaseThird(CTowerSoldier &self, game::simulation::ObjectBase *settler, game::simulation::ObjectBase *object)
{
    const int nb = FindNeighbourBuilding(ISettlerRole::MovingOf(settler).Player(), static_cast<uint32_t>(static_cast<int>(ISettlerRole::MovingOf(settler).pos)));
    const uint16_t wordC = ISettlerRole::MovingOf(settler).type;
    const bool flag = game::simulation::TypeByteTable::Entries()[wordC] == 3;
    if (nb > 0) {
        AttachFound(self, settler, object, nb, ::config::ConfigVariables::Value(::config::ConfigVariable::LOGIC_TowerDoorGuardExtraDmg), flag);
        return;
    }
    const uint32_t threshold = self.lastEventTick + 0x2D;
    if (static_cast<uint32_t>(game::CGameClock::Instance().GetTick()) < threshold) {
        DefaultTask(self, settler);
        return;
    }
    self.NotifyTargetRole(settler);
}

/* 0x45EB00 (virtual slot 6; thiscall, one argument: the settler; ret 4). See the header. */
void CTowerSoldier::Slot6(game::simulation::ObjectBase *settler)
{
    if (state == 16) {
        /* state 16 with a target: the target's value and, for the local player's target, an alert; then the tick */
        game::simulation::ObjectBase *target = CObjectList::Instance()[taskObjectId];
        if (target != nullptr && target->HasFlag(ObjectFlags::Bit25)) {
            const uint32_t owner = MovingOf(settler).Player();
            const uint32_t tableValue = OwnerBlockDword(owner);
            const int notifyValue = static_cast<int>(tableValue * byte2F + 0x7F) >> 8;
            const uint32_t targetOwner = target->Player();
            if (targetOwner == static_cast<uint32_t>(::game::CPlayerManager::LocalPlayer())) {
                const uint32_t pos = static_cast<uint32_t>(static_cast<int>(target->pos));
                game::AlertSlots::Instance().Add(PosX(pos), PosY(pos));
            }
            target->CallNotifyWithValue(static_cast<uint32_t>(notifyValue), owner);
            lastEventTick = static_cast<uint32_t>(game::CGameClock::Instance().GetTick());
        }
    } else if (state != 17) {
        return;
    }

    /* the switch on the byte +0x2D */
    game::simulation::ObjectBase *object = CObjectList::Instance()[targetId];
    const uint8_t sub = byte2D;
    if (sub > 3) {
        DefaultTask(*this, settler);
        return;
    }
    switch (sub) {
    case 0:
        return;
    case 1: {
        /* a neighbour building of the role's object (+0x48 as the position); none: the rival case */
        const int nb = FindNeighbourBuilding(object->Player(),
                                             static_cast<uint32_t>(static_cast<game::simulation::CBuilding *>(object)->point48));
        if (nb > 0)
            CaseNeighbour(*this, settler, object, nb);
        else
            CaseRival(*this, settler, object);
        return;
    }
    case 2:
        CaseRival(*this, settler, object);
        return;
    default:
        CaseThird(*this, settler, object);
        return;
    }
}

} /* namespace settlers */
} /* namespace roles */
} /* namespace game */

/* hook entry: 0x45E820 (see Construct) */
game::roles::settlers::CTowerSoldier *CC_THISCALL S4R_CTowerSoldier_Construct(game::roles::settlers::CTowerSoldier *self)
{
    game::roles::settlers::CTowerSoldier *result = self->Construct();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* hook entry: 0x45E870 (see TypeId) */
CC_THISCALL int S4R_CTowerSoldier_TypeId(game::roles::settlers::CTowerSoldier *self)
{
    const int result = self->TypeId();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* hook entry: 0x45E850 (see Slot7) */
CC_THISCALL void S4R_CTowerSoldier_Slot7(game::roles::settlers::CTowerSoldier *self, game::simulation::ObjectBase *target)
{
    self->Slot7(target);
    S4R_NO_TAIL_JUMP();
}


/* 0x45E990 (virtual slot 1; thiscall, one argument: the stream; ret 4): the base dump, then " 1 ", then the bytes +0x2C to
   +0x2F as ints and the dword +0x30 as unsigned, each surrounded by spaces. */
void game::roles::settlers::CTowerSoldier::Dump(msvc6::OStream &stream)
{
    game::roles::ISettlerRole::DumpBase(this, stream);
    msvc6::OStream &s = stream;
    s << (char)(' ') << (unsigned)(1) << (char)(' ');
    s << (char)(' ') << (int)(byte2C) << (char)(' ');
    s << (char)(' ') << (int)(byte2D) << (char)(' ');
    s << (char)(' ') << (int)(byte2E) << (char)(' ');
    s << (char)(' ') << (int)(byte2F) << (char)(' ');
    s << (char)(' ') << (unsigned)(lastEventTick) << (char)(' ');
}

/* hook entry: 0x45E990 (see Dump) */
CC_THISCALL void S4R_CTowerSoldier_Dump(game::roles::settlers::CTowerSoldier *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}

/* hook entry: 0x45F320 (see FindRivalTarget) */
int CC_CDECL S4R_FindRivalTarget(int group, uint32_t pos)
{
    const int result = game::roles::settlers::FindRivalTarget(group, game::map::MapPosition(static_cast<int>(pos)));
    S4R_NO_TAIL_JUMP();
    return result;
}

/* hook entry: 0x45F230 (see FindNeighbourBuilding) */
int CC_CDECL S4R_FindNeighbourBuilding(int player, uint32_t pos)
{
    const int result = game::roles::settlers::FindNeighbourBuilding(player, pos);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* hook entry: 0x45EAC0 (see LogicStep) */
CC_THISCALL void S4R_CTowerSoldier_LogicStep(game::roles::settlers::CTowerSoldier *self, game::simulation::ObjectBase *settler)
{
    self->LogicStep(settler);
    S4R_NO_TAIL_JUMP();
}

/* hook entry: 0x45EEF0 (see Release) */
CC_THISCALL uint8_t S4R_CTowerSoldier_Release(game::roles::settlers::CTowerSoldier *self, game::simulation::ObjectBase *settler, int value)
{
    const uint8_t result = self->Release(settler, value);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* hook entry: 0x45F580 (see Slot17) */
CC_THISCALL void S4R_CTowerSoldier_Slot17(game::roles::settlers::CTowerSoldier *self, int unused)
{
    self->Slot17(unused);
    S4R_NO_TAIL_JUMP();
}

/* hook entry: 0x45EEA0 (see ReleaseStep) */
CC_THISCALL void S4R_CTowerSoldier_ReleaseStep(game::roles::settlers::CTowerSoldier *self, game::simulation::ObjectBase *settler)
{
    self->ReleaseStep(settler);
    S4R_NO_TAIL_JUMP();
}

/* hook entry: 0x45EA60 (see Slot3) */
CC_THISCALL void S4R_CTowerSoldier_Slot3(game::roles::settlers::CTowerSoldier *self, game::simulation::ObjectBase *settler)
{
    self->Slot3(settler);
    S4R_NO_TAIL_JUMP();
}

/* hook entry: 0x45EA70 (see Reset) */
CC_THISCALL void S4R_CTowerSoldier_Reset(game::roles::settlers::CTowerSoldier *self, game::simulation::ObjectBase *settler)
{
    self->Reset(settler);
    S4R_NO_TAIL_JUMP();
}

/* hook entry: 0x45EA90 (see CreateWalk) */
CC_THISCALL game::movement::CWalking *S4R_CTowerSoldier_CreateWalk(game::roles::settlers::CTowerSoldier *self, game::simulation::ObjectBase *settler)
{
    game::movement::CWalking *walk = self->CreateWalk(settler);
    S4R_NO_TAIL_JUMP();
    return walk;
}

/* hook entry: 0x45E860 (see Kind) */
CC_THISCALL int S4R_CTowerSoldier_Kind(game::roles::settlers::CTowerSoldier *self)
{
    const int result = static_cast<int>(self->Kind());
    S4R_NO_TAIL_JUMP();
    return result;
}

/* hook entry: 0x45E8B0 (thiscall, one argument: the stream; ret 4); returns the role */
CC_THISCALL void *S4R_CTowerSoldier_Load(game::roles::settlers::CTowerSoldier *self, void *stream)
{
    self->Load(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP();
    return self;
}

/* hook entry: 0x45E880 (thiscall, one argument: the flags; ret 4; returns this) */
CC_THISCALL game::roles::settlers::CTowerSoldier *S4R_CTowerSoldier_ScalarDelete(game::roles::settlers::CTowerSoldier *self, unsigned flags)
{
    game::roles::settlers::CTowerSoldier *result = self->ScalarDelete(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* hook entry: 0x45EB00 (see Slot6) */
CC_THISCALL void S4R_CTowerSoldier_Slot6(game::roles::settlers::CTowerSoldier *self, game::simulation::ObjectBase *settler)
{
    self->Slot6(settler);
    S4R_NO_TAIL_JUMP();
}

/* hook entry: 0x45EF30 (see NotifyTargetRole) */
CC_THISCALL void S4R_CTowerSoldier_NotifyTargetRole(game::roles::settlers::CTowerSoldier *self, game::simulation::ObjectBase *settler)
{
    self->NotifyTargetRole(settler);
    S4R_NO_TAIL_JUMP();
}

/* hook entry: 0x45F000 (see WalkOrNotify) */
CC_THISCALL void S4R_CTowerSoldier_WalkOrNotify(game::roles::settlers::CTowerSoldier *self, game::simulation::ObjectBase *settler)
{
    self->WalkOrNotify(settler);
    S4R_NO_TAIL_JUMP();
}

/* hook entry: 0x45EF60 (see CTowerSoldier::FindWalkerTarget) */
uint8_t CC_THISCALL S4R_CTowerSoldier_FindWalkerTarget(game::roles::settlers::CTowerSoldier *self, game::simulation::ObjectBase *settler, int pos)
{
    const uint8_t result = self->FindWalkerTarget(settler, game::map::MapPosition(pos)) ? 1 : 0;
    S4R_NO_TAIL_JUMP();
    return result;
}

/* hook entry: 0x45F030 (see CTowerSoldier::ConvertEventIntoGoal) */
void CC_THISCALL S4R_CTowerSoldier_Slot14(game::roles::settlers::CTowerSoldier *self, game::simulation::ObjectBase *settler, const uint8_t *event)
{
    self->ConvertEventIntoGoal(settler, event);
    S4R_NO_TAIL_JUMP();
}

/* hook entry: 0x45F540 (see CTowerSoldier::SetAssignment); eax is the result, as the caller (AssignSlot) reads it */
uint32_t CC_THISCALL S4R_CTowerSoldier_SetAssignment(game::roles::settlers::CTowerSoldier *self, uint8_t index, uint32_t mode, uint8_t flag)
{
    const uint32_t result = self->SetAssignment(index, mode, flag);
    S4R_NO_TAIL_JUMP();
    return result;
}
