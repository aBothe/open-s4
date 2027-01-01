/**
 * @file CSettlers.cpp
 * @brief CSettlers (our name, no RTTI; the settler manager at 0x72C450): Report (0x455660) and the Lookup thunk (0x455720)
 * @details
 *   The manager holds the settlers' `util::BlockPool` first, then three 9 x 67 dword tables. `util::BlockPool` has the pool
 *   discipline as methods (`AllocBlock(size)` with the "Sizes mismatch." throw, `FreeBlock(block)`); the settler, animal, pile,
 *   building and deco pools call them on their own pool, and the settler and animal allocs also throw on a too large size, as the
 *   original. The pool users (`CSettler::AllocBlock/FreeBlock`, `NearestObject`, the big temple role, the call-event roles and the
 *   settler save write) read the object only through `CSettlers::Instance()`.
 *   Report (0x455660, thiscall, id, x, y; ret 0xC, hooked): searches the 1000-entry neighbour table at 0x66E6ED (pairs of signed
 *   bytes, x then y, 4 bytes a step) for the first free cell (inside the square map, no id in the cell word 0x681E08, the record of
 *   the cell at 0x681DFC with a sector in its TileRecord). The id goes into the cell, the settler (`CObjectList::Instance()[id]`)
 *   gets pos = (x << 16) + y, and it sends its own goal (`GoalTable::SendOwnGoal`, rebuilt). Boundary (original): none.
 *   Open: the packed pos here is (x << 16) + y, while ObjectBase.hpp names x in bits 4..15 and y in 20..31; one of the two is wrong
 *   and is not yet settled.
 *   Lookup (0x455720, thiscall, a, b; ret 8, hooked): the dword at this + 0x1C + (67 * a + b) * 4; inline in the header, the thunk is here.
 *   PlaceOrder (0x455370), UncountSettler (0x4558A0), UnlinkFromGrid (0x4557C0) and FindSettlerCell (0x457F10) are rebuilt
 *   here; their hooks are in the kHooks table. The EH frame of none of them is used (none has one).
 *   Checked: checkrets 0 mismatches; seed traces on Romans 1 and the dark test map identical with the four hooks skipped and with
 *   the baselines (`Lookup` ran 26 and 87 times, `AllocBlock` 161 and 109 times from original callers); a random map renders and
 *   exits normally. Not exercised: `Report`, the settler save and `PlaceOrder`.
 */

#include "game/roles/ISettlerRole.hpp"
#include "game/objects/CSettler.hpp"
#include "game/map/TileRecord.hpp"
#include "game/map/CTiling.hpp"
#include "game/map/Landscape.hpp"
#include "msvc6.h"
#include "game/CGameSettings.hpp"
#include "game/simulation/CSettlers.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/roles/GoalTable.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/objects/MovingEntity.hpp"
#include "game/objects/TypeByteTable.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/ecosector/CEcoSector.hpp"
#include "game/tasks/CEntityEvent.hpp"
#include "game/EntityConstants.hpp"
#include "game/CPlayerManager.hpp"
#include "CInputProcessor.hpp"
#include "game/roles/piles/PileConstants.hpp"
#include "game/cheats/CHJBMgr.hpp"
#include "game/statistics/CStatistic.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/ai/taskforce/CAITaskForceMember.hpp"
#include "game/map/HexDistance.hpp"
#include "game/CellOffsetTable.hpp"
#include "game/roles/SettlerTables.hpp"

game::simulation::CSettlers game::simulation::CSettlers::s_instance;

namespace game::simulation {

namespace {

/* the neighbour offsets: pairs of signed bytes, 4 bytes per step (the y byte at ebx-1, the x byte at ebx) */
#define CELL_OFFSET_TABLE_END   (::game::CellOffsetTable::Steps() + 4 * 1000)
/* the tables of the constructor (0x454A30): the flag table of the types is TypeByteTable (0x72E0B4); the class byte table (0x72E0FC,
   0x46 bytes like it) and the role table (0x72E148, 0xF0A dwords) are zeroed; the keyed records (0x5C9120 in the original;
   the key in byte 0, ended by a key of 0) give the two byte tables their values */
constexpr uint8_t kKeyedRecords[31][4] = {
    {29, 2, 1, 0}, {30, 2, 2, 0}, {31, 2, 3, 0}, {32, 3, 1, 0}, {33, 3, 2, 0},
    {34, 3, 3, 0}, {35, 4, 1, 0}, {36, 4, 2, 0}, {37, 4, 3, 0}, {38, 4, 1, 0},
    {39, 4, 2, 0}, {40, 4, 3, 0}, {41, 4, 1, 0}, {42, 4, 2, 0}, {43, 4, 3, 0},
    {44, 5, 4, 0}, {45, 6, 0, 0}, {46, 7, 0, 0}, {47, 7, 0, 0}, {48, 7, 0, 0},
    {49, 7, 0, 0}, {50, 7, 0, 0}, {52, 7, 0, 0}, {53, 1, 0, 0}, {54, 4, 0, 0},
    {55, 1, 0, 0}, {60, 14, 0, 0}, {61, 4, 1, 0}, {62, 4, 2, 0}, {63, 4, 3, 0},
    {0, 0, 0, 0},
};
constexpr unsigned kByteTableSize = 0x46;
constexpr unsigned kRoleTableDwords = 0xF0A;
/* a word per cell: the object id that occupies it (0x681E08) */
/* a word per cell: the record index of the cell (0x681DFC) */

}

/* 0x455660 (thiscall, three arguments; ret 0xC) */
bool CSettlers::Report(int id, int x, int y)
{
    const int width = (game::map::Landscape::Get().Size());
    for (const int8_t *p = game::CellOffsetTable::Steps(); p < CELL_OFFSET_TABLE_END; p += 4) {
        /* the original's pairing: the second argument (x) with the byte at ebx-1, the third (y) with the byte at ebx */
        const int nx = y + p[0];  /* the y argument, the byte at ebx */
        const int ny = x + p[-1]; /* the x argument, the byte at ebx-1 */
        /* both must be inside the square map (the unsigned compare also refuses negative values) */
        if (static_cast<unsigned>(nx) >= static_cast<unsigned>(width) || static_cast<unsigned>(ny) >= static_cast<unsigned>(width)) {
            continue;
        }
        const int cell = width * nx + ny;
        if (::game::map::Landscape::Get().CellWords()[cell] != 0) {
            continue;
        }
        const uint32_t record = game::map::Landscape::Get().TileIds()[cell];
        if (::game::map::TileRecord::At(record).Sector() == 0) {
            continue;
        }
        /* the first free cell: the id goes into the cell, the settler's position is set and it sends its goal */
        ::game::map::Landscape::Get().CellWords()[cell] = static_cast<uint16_t>(id);
        ObjectBase *settler = CObjectList::Instance()[id];
        settler->pos = (nx << 16) + ny; /* the original's packed value (x shifted up); see ObjectBase.hpp for the pos note */
        game::roles::GoalTable::SendOwnGoal(settler);
        return true;
    }
    return false;
}

}

bool CC_THISCALL S4R_CSettlers_Report(game::simulation::CSettlers *self, int id, int x, int y)
{
    const bool found = self->Report(id, x, y);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret N (checkrets) */
    return found;
}

CC_THISCALL uint32_t S4R_CSettlers_Lookup(game::simulation::CSettlers *self, unsigned a, unsigned b)
{
    return self->Lookup(a, b);
}

namespace game::simulation {

/* 0x455A90 (thiscall with the manager's ecx never read: static here; two stack arguments: the building id and the settler id;
   ret 8; eax at the ret is the slot-20 result). The original keeps an EH frame whose handler (0x5B3898, FuncInfo 0x60FFB8) has no
   try block: it only unwinds, so it is not reproduced. The record is a CEntityEvent (0x18 bytes) on the stack, as the original's
   local, and no destructor runs on the normal path. Bug of the original fixed: a settler id whose object is not of kind 1 gave
   a null object that was read; here the answer is 0. */
uint32_t CSettlers::ReleaseSettlerToBuilding(uint32_t buildingId, uint32_t settlerId)
{
    game::simulation::ObjectBase *const candidate = CObjectList::Instance()[settlerId];
    game::simulation::ObjectBase *const settler =
        (candidate != nullptr && static_cast<uint8_t>(candidate->kind) == 1) ? candidate : nullptr;
    if (settler == nullptr)
        return 0;
    settler->RemoveFlag(ObjectFlags::SettlerGoal);
    if (static_cast<int>(settler->Player()) == game::CPlayerManager::LocalPlayer())
        game::CInputProcessor::Instance().RemoveId(static_cast<int>(settlerId));
    settler->ReleaseIdInManager();
    /* 0x454700 (thiscall: the settler in ecx, the building's id as the argument; ret 4; ObjectBase::GiveOwnIdTo) */
    S4R_ObjectBase_GiveOwnIdTo(settler, buildingId);
    game::tasks::CEntityEvent event(1, 0, static_cast<int>(buildingId), 0, 0);
    return settler->CallPostEvent(&event);
}

/* 0x455B50 (thiscall with the manager's ecx never read: static here; two stack arguments: the building id and the settler class;
   ret 8; eax at the ret is the settler's id, or 0 at every failed check). The name is a guess. The building (kind 8) has an AI
   record (ObjectBase::aiMember, +0x10) whose pairedId (+0x02) is the settler's id; the id must be above zero. The settler must be
   of kind 1 with bits 25 and SettlerGoal set and Held clear (the original's test flags & 0x200A000 == 0x2002000), and its class
   (the low nibble of the flags) must be 2 or 3 and equal the argument. The building and the settler need the same player, and
   the sector of the building's cell (CellOfPoint4C, the territory word of that cell, then the record's sector) must equal the
   sector of the settler's cell (CellIndex). Then the settler loses SettlerGoal, leaves the selection when its player is the local
   one, releases its id in the manager, takes the building's id (0x454700, not rebuilt here: GiveOwnIdTo) and gets the
   CEntityEvent {0x5C2524, 1, 0, building id, 0, 0} through its vtable slot 20. The EH frame is not reproduced: it only unwinds. */
uint32_t CSettlers::ReleasePairedSettler(uint32_t buildingId, int32_t settlerClass)
{
    ObjectBase *const building = CObjectList::Instance()[buildingId];
    if (building == nullptr || building->kind != ObjectKind::Building) {
        return 0;
    }
    const game::ai::taskforce::CAITaskForceMember *const record = building->aiMember;
    if (record == nullptr) {
        return 0;
    }
    const uint32_t settlerId = record->pairedId;
    if (static_cast<int32_t>(settlerId) <= 0) {
        return 0;
    }
    ObjectBase *const settler = CObjectList::Instance()[settlerId];
    if (settler == nullptr || settler->kind != ObjectKind::Settler) {
        return 0;
    }
    const ObjectFlags needed = ObjectFlags::Bit25 | ObjectFlags::SettlerGoal;
    if ((settler->flags & needed) != needed || settler->HasFlag(ObjectFlags::Held)) {
        return 0;
    }
    const game::simulation::ObjectClass settlerFlagClass = settler->FlagClass();
    if ((settlerFlagClass != game::simulation::ObjectClass::Swordsman && settlerFlagClass != game::simulation::ObjectClass::Bowman) || static_cast<unsigned>(settlerFlagClass) != static_cast<unsigned>(settlerClass)) {
        return 0;
    }
    if (building->Player() != settler->Player()) {
        return 0;
    }
    /* the sector of the building's cell and of the settler's cell: the territory word of the cell, then its record's sector */
    const uint32_t buildingCell = static_cast<uint32_t>(static_cast<game::simulation::CBuilding *>(building)->CellOfPoint4C());
    const uint32_t buildingSector = game::map::TileRecord::At(game::map::Landscape::Get().TerritoryIndex()[buildingCell]).Sector();
    const uint32_t settlerCell = settler->CellIndex();
    const uint32_t settlerSector = game::map::TileRecord::At(game::map::Landscape::Get().TerritoryIndex()[settlerCell]).Sector();
    if (buildingSector != settlerSector) {
        return 0;
    }
    settler->RemoveFlag(ObjectFlags::SettlerGoal);
    if (static_cast<int>(settler->Player()) == game::CPlayerManager::LocalPlayer())
        game::CInputProcessor::Instance().RemoveId(static_cast<int>(settlerId));
    settler->ReleaseIdInManager();
    settler->GiveOwnIdTo(buildingId);
    game::tasks::CEntityEvent event(1, 0, static_cast<int>(buildingId), 0, 0);
    settler->CallPostEvent(&event);
    return settlerId;
}

/* 0x454A30 (thiscall, no arguments; ret 0; returns this): the constructor, see the header. The original's byte stores into the
   tables are the same stores here; the order of the original is kept (pool, count, byte, the three tables, the keyed records, grids). */
CSettlers *CSettlers::Construct()
{
    pool.Init(0x68, 0x20, 0);
    settlerCount = 0;
    settlerValuesLoadGuard = 0; /* the byte at +0x1A (the original stores a byte, not the word) */

    uint8_t *const typeFlags = const_cast<uint8_t *>(TypeByteTable::Entries());
    uint8_t *const classBytes = game::roles::SettlerTables::Instance().classBytes;
    auto *const roles = game::roles::SettlerTables::Instance().entries;
    __builtin_memset(typeFlags, 0, kByteTableSize);
    __builtin_memset(classBytes, 0, kByteTableSize);
    __builtin_memset(static_cast<void *>(roles), 0, kRoleTableDwords * sizeof(uint32_t));

    /* a record is key, the type flag, the class byte, one unused byte; the walk stops at a key of zero */
    for (const uint8_t *record = kKeyedRecords[0]; record[0] != 0; record += 4) {
        typeFlags[record[0]] = record[1];
        classBytes[record[0]] = record[2];
    }

    __builtin_memset(grids, 0, sizeof(grids));
    return this;
}

/* 0x454AF0 (thiscall, no arguments; ret 0): the three grids (+0x1C, +0x988, +0x12F4, 603 dwords each, back to back) are zeroed;
   then virtual slot 5 (+0x14) of the CHJBMgr object at the global 0x629BCC runs with that object as ecx. */
void CSettlers::ClearGrids()
{
    __builtin_memset(grids, 0, sizeof(grids));
    game::cheats::CHJBMgr::Current()->Reset();
}

/* 0x455570 (thiscall, one stack argument: the object id; ret 4): see CSettlers.hpp. The object's +0x64 is read as a role for every
   type (the original does the same); the role's slot 18 answers 0x12 to block the AddToWord24 step. */
void CSettlers::ReleaseById(unsigned id)
{
    game::simulation::ObjectBase *const obj = CObjectList::Instance()[id];
    if (obj == nullptr) /* bug of the original fixed: a stale id was read */
        return;
    const unsigned player = obj->playerAndRace >> 4;
    const unsigned type = obj->type;
    if (type < 0x43u) {
        if (obj->FlagClass() != game::simulation::ObjectClass::Civilian) {
            UnlinkFromGrid(obj);
        } else {
            const unsigned cell = obj->CellIndex();
            const uint16_t tileWord = game::map::Landscape::Get().TileIds()[cell];
            const unsigned sectorIndex = game::map::TileRecord::At(tileWord).EcoSector();
            if (sectorIndex > 0u) {
                game::ecosector::CEcoSector *const sector =
                    game::ecosector::CEcoSectorManager::SectorSlot(sectorIndex);
                if (static_cast<unsigned>(sector->owner) == player) {
                    if (obj->HasFlag(ObjectFlags::InCellList))
                        sector->Remove(id);
                    /* the role at +0x64 and its virtual slot 18 (+0x48) */
                    const uint32_t roleAnswer = static_cast<uint32_t>(static_cast<CSettler *>(obj)->role->VirtualRoleId());
                    if (roleAnswer != 0x12u && obj->HasNoFlag(ObjectFlags::RoleFirst) && (obj->HasNoFlag(ObjectFlags::Held) || obj->HasFlag(ObjectFlags::AreaWatchOff))) {
                        sector->AddToWord24(static_cast<int>(type), -1);
                        obj->RemoveFlag(ObjectFlags::AreaWatchOff);
                    }
                }
            }
        }
        UncountSettler(player, type);
    }
    --settlerCount;
    if (game::cheats::CHJBMgr::ResetFlag() == static_cast<int32_t>(id))
        game::cheats::CHJBMgr::ResetFlag() = 0;
}

namespace {

/* the two list words of an object (MovingEntity's previousListId at +0x28 and nextListId at +0x2A), read at the same offsets on any
   object: the original does the same for every type; a null object is written at the offset (a crash, as the original) */
struct ListLinks {
    uint8_t unnamed00[0x28];
    uint16_t previousListId;
    uint16_t nextListId;
};
static_assert(offsetof(ListLinks, previousListId) == 0x28 && offsetof(ListLinks, nextListId) == 0x2A, "ListLinks");

uint16_t &PreviousListId(const void *object)
{
    return static_cast<ListLinks *>(const_cast<void *>(object))->previousListId;
}

uint16_t &NextListId(const void *object)
{
    return static_cast<ListLinks *>(const_cast<void *>(object))->nextListId;
}

}

/* 0x4558E0 (thiscall, three stack arguments: the owner id, then a and b; ret 0xC; returns the id of the settler taken, or 0 when
   none). The name is a guess. The key is the sector of the owner's cell (CellOfPoint4C, the tile word of TileIds, the record's
   sector). The candidates are the chain of Lookup(the owner's player, a), linked by the next id at +0x2A: a candidate has the
   bit SettlerGoal set, its cell has the same sector key, and its HexDistance from the owner (x difference first, the packed
   positions: x unsigned, y signed) is below b and below the best so far (the best starts at 0xFFFFFFFF). The best one loses
   SettlerGoal, leaves the selection when the owner's player is the local one, releases its id, takes the owner's id (0x454700,
   GiveOwnIdTo) and gets the CEntityEvent {0x5C2524, 1, 0, owner id, 0, 0} through its vtable slot 20. The original's `a` slot is
   reused as the result (zeroed after the lookup). The EH frame is not reproduced: it only unwinds. Bug of the original kept: a
   null owner is read at +0x4C (access violation). */
uint32_t CSettlers::TakeNearestSettler(uint32_t ownerId, uint32_t a, uint32_t b)
{
    ObjectBase *const owner = CObjectList::Instance()[ownerId];
    const uint32_t ownerCell = static_cast<uint32_t>(static_cast<game::simulation::CBuilding *>(owner)->CellOfPoint4C());
    const uint32_t key = game::map::TileRecord::At(game::map::Landscape::Get().TileIds()[ownerCell]).Sector();
    const uint32_t ownerPlayer = owner->Player();
    uint32_t found = 0;
    uint32_t bestDistance = 0xFFFFFFFFu;
    for (uint32_t id = Lookup(ownerPlayer, a); id != 0;) {
        ObjectBase *const candidate = CObjectList::Instance()[id];
        if (candidate->HasFlag(ObjectFlags::SettlerGoal)) {
            const uint32_t cell = candidate->CellIndex();
            if (game::map::TileRecord::At(game::map::Landscape::Get().TileIds()[cell]).Sector() == key) {
                const uint32_t distance = static_cast<uint32_t>(
                    game::map::HexDistance(owner->pos.X() - candidate->pos.X(), owner->pos.Y() - candidate->pos.Y()));
                if (distance < b && distance < bestDistance) {
                    bestDistance = distance;
                    found = id;
                }
            }
        }
        id = NextListId(candidate);
    }
    if (found == 0) {
        return 0;
    }
    ObjectBase *const settler = CObjectList::Instance()[found];
    settler->RemoveFlag(ObjectFlags::SettlerGoal);
    if (static_cast<int>(ownerPlayer) == game::CPlayerManager::LocalPlayer())
        game::CInputProcessor::Instance().RemoveId(static_cast<int>(found));
    settler->ReleaseIdInManager();
    settler->GiveOwnIdTo(ownerId);
    game::tasks::CEntityEvent event(1, 0, static_cast<int>(ownerId), 0, 0);
    settler->CallPostEvent(&event);
    return found;
}

/* 0x455370 (thiscall, six stack arguments; ret 0x18; returns left at every exit: the eax the caller 0x47FC02 returns on).
   The loop runs while left is not 0 and the offset is inside the spiral table; each offset is 4 bytes (dx at -1, dy at 0). */
uint32_t CSettlers::PlaceOrder(int x, int y, int player, int kind, int left, int addCount)
{
    const int8_t *offset = game::CellOffsetTable::Steps();
    /* the end of the table (the original's bound, 0x681F6D, lies 700 bytes past it) */
    const int8_t *const end = game::CellOffsetTable::kSpiralBytes + sizeof(game::CellOffsetTable::kSpiralBytes);
    for (; offset < end && left != 0; offset += 4) {
        const int width = game::map::Landscape::Get().Size();   /* read again after each AddSettler, as the original does */
        const int nx = x + offset[-1];
        const int ny = y + offset[0];
        if (static_cast<unsigned>(nx) < static_cast<unsigned>(width) && static_cast<unsigned>(ny) < static_cast<unsigned>(width)) {
            const int cell = width * ny + nx;
            if (game::map::Landscape::Get().CellWords()[cell] == 0 && (game::map::Landscape::Get().CellFlags()[cell] & 0x39u) == 0) {
                if (AddSettler(static_cast<unsigned>(nx), static_cast<unsigned>(ny), static_cast<unsigned>(player),
                               static_cast<unsigned>(kind), addCount) != 0)
                    --left;
            }
        }
    }
    return static_cast<uint32_t>(left);
}

/* 0x4558A0 (thiscall, two stack arguments; ret 8; the callers read no value) */
void CSettlers::UncountSettler(unsigned player, unsigned kind)
{
    int32_t *counts = reinterpret_cast<int32_t *>(grids[1]);
    int32_t &count = counts[kind + player * 67u];
    if (count > 0)
        --count;
    /* the statistics object takes the event back (CStatistic::UncountEvent, 0x4B90B0; the original's eax is not read) */
    game::statistics::CStatistic::Instance().UncountEvent(static_cast<int>(player), static_cast<int>(kind));
}

/* 0x4557C0 (thiscall, one stack argument: the object; ret 4; the callers read no value). The original's eax at the ret is not kept. */
void CSettlers::UnlinkFromGrid(ObjectBase *obj)
{
    obj->RemoveFlag(ObjectFlags::InCellList | ObjectFlags::Bit30);
    const unsigned player = obj->Player();
    const unsigned index = obj->type + player * 67u;
    int32_t *counts = reinterpret_cast<int32_t *>(grids[2]);
    if (counts[index] > 0)
        --counts[index];

    const uint16_t previousId = PreviousListId(obj);
    const uint16_t nextId = NextListId(obj);
    if (previousId == 0) {
        grids[0][index] = nextId;
    } else {
        ObjectBase *neighbour = CObjectList::Instance()[previousId];
        if (neighbour == nullptr || static_cast<uint8_t>(neighbour->kind) != 1)
            neighbour = nullptr;
        NextListId(neighbour) = nextId;
    }
    if (nextId != 0) {
        ObjectBase *neighbour = CObjectList::Instance()[nextId];
        if (neighbour == nullptr || static_cast<uint8_t>(neighbour->kind) != 1)
            neighbour = nullptr;
        PreviousListId(neighbour) = previousId;
    }
    PreviousListId(obj) = 0;
    NextListId(obj) = 0;
}

/* 0x457F10 (stdcall, three stack arguments; ret 0xC; returns bool). The count is the word at 0x66E5FA, inclusive: count + 1 offsets. */
bool CSettlers::FindSettlerCell(int *x, int *y, int sector)
{
    if (sector <= 0)
        return false;
    const int width = game::map::Landscape::Get().Size();
    const int xv = *x;
    const int yv = *y;
    const int count = game::CellOffsetTable::NeighbourLastStep();
    int i = 0;
    while (i <= count) {
        const int8_t *offset = game::CellOffsetTable::Steps() + 4 * i;
        const int nx = xv + offset[-1];
        const int ny = yv + offset[0];
        ++i;
        if (static_cast<unsigned>(nx) < static_cast<unsigned>(width) && static_cast<unsigned>(ny) < static_cast<unsigned>(width)) {
            const int cell = width * ny + nx;
            if ((game::map::Landscape::Get().CellFlags()[cell] & 0x21u) == 0 && game::map::Landscape::Get().CellWords()[cell] == 0) {
                const uint32_t owner = game::map::CTiling::TileIdGrid(0)[cell];
                const game::map::TileRecord &record = game::map::TileRecord::At(owner);
                if (record.EcoSectorIndex() == static_cast<uint32_t>(sector)) {
                    *x = nx;
                    *y = ny;
                    return true;
                }
            }
        }
    }
    return false;
}

} /* namespace game::simulation */

void CC_THISCALL S4R_CSettlers_ClearGrids(game::simulation::CSettlers *self)
{
    self->ClearGrids();
    S4R_NO_TAIL_JUMP(); /* keeps the ret 0 of this function */
}

/* 0x454A30 (thiscall, no arguments; ret 0; returns self) */
game::simulation::CSettlers *CC_THISCALL S4R_CSettlers_Construct(game::simulation::CSettlers *self)
{
    return self->Construct();
}

/* hook entry: 0x455570 (thiscall, one stack argument: the id; ret 4; see CSettlers::ReleaseById) */
void CC_THISCALL S4R_CSettlers_ReleaseById(game::simulation::CSettlers *self, unsigned id)
{
    self->ReleaseById(id);
    S4R_NO_TAIL_JUMP();
}

/* hook entry: 0x455A90 (see CSettlers::ReleaseSettlerToBuilding); the manager is not read, so self is unused */
uint32_t CC_THISCALL S4R_CSettlers_ReleaseSettlerToBuilding(game::simulation::CSettlers *self, uint32_t buildingId, uint32_t settlerId)
{
    (void)self;
    const uint32_t result = game::simulation::CSettlers::ReleaseSettlerToBuilding(buildingId, settlerId);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* hook entry: 0x4558E0 (thiscall, three stack arguments; ret 0xC; see CSettlers::TakeNearestSettler) */
uint32_t CC_THISCALL S4R_CSettlers_TakeNearestSettler(game::simulation::CSettlers *self, uint32_t ownerId, uint32_t a, uint32_t b)
{
    const uint32_t result = self->TakeNearestSettler(ownerId, a, b);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* hook entry: 0x455B50 (thiscall with the manager never read; two stack arguments; ret 8; see CSettlers::ReleasePairedSettler) */
uint32_t CC_THISCALL S4R_CSettlers_ReleasePairedSettler(game::simulation::CSettlers *self, uint32_t buildingId, int32_t settlerClass)
{
    (void)self;
    const uint32_t result = game::simulation::CSettlers::ReleasePairedSettler(buildingId, settlerClass);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* hook entry: 0x455370 (thiscall, six stack arguments; ret 0x18; returns left, see CSettlers::PlaceOrder) */
uint32_t CC_THISCALL S4R_CSettlers_PlaceOrder(game::simulation::CSettlers *self, int x, int y, int player, int kind, int left, int addCount)
{
    const uint32_t result = self->PlaceOrder(x, y, player, kind, left, addCount);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 0x18 of this function */
    return result;
}

/* hook entry: 0x4558A0 (thiscall, two stack arguments; ret 8) */
void CC_THISCALL S4R_CSettlers_UncountSettler(game::simulation::CSettlers *self, unsigned player, unsigned kind)
{
    self->UncountSettler(player, kind);
    S4R_NO_TAIL_JUMP();
}

/* hook entry: 0x4557C0 (thiscall, one stack argument; ret 4) */
void CC_THISCALL S4R_CSettlers_UnlinkFromGrid(game::simulation::CSettlers *self, game::simulation::ObjectBase *obj)
{
    self->UnlinkFromGrid(obj);
    S4R_NO_TAIL_JUMP();
}

/* hook entry: 0x457F10 (stdcall, three stack arguments; ret 0xC; no `this`) */
bool CC_STDCALL S4R_CSettlers_FindSettlerCell(int *x, int *y, int sector)
{
    const bool found = game::simulation::CSettlers::FindSettlerCell(x, y, sector);
    S4R_NO_TAIL_JUMP();
    return found;
}

namespace game::simulation {

/* 0x455CD0 (thiscall, two stack arguments; ret 8): see CSettlers.hpp. The distance compare is unsigned. The EH frame (handler
   0x5B38D8) has no catch block and is not reproduced. */
uint32_t CSettlers::TakeNearestForVehicle(uint32_t vehicleId, uint32_t settlerClass)
{
    ObjectBase *const vehicle = CObjectList::Instance()[vehicleId];
    if (vehicle == nullptr)
        return 0;
    if (static_cast<uint8_t>(vehicle->kind) != 4 && static_cast<uint8_t>(vehicle->kind) != 2)
        return 0;
    const uint16_t tile = game::map::Landscape::Get().TileIds()[vehicle->CellIndex()];
    const uint32_t sector = game::map::TileRecord::At(tile).EcoSector();
    const uint32_t player = vehicle->Player();
    uint32_t bestDistance = 0xFFFFFFFFu;
    uint32_t next = Lookup(player, settlerClass);
    if (next == 0)
        return 0;
    uint32_t best = 0;
    do {
        const uint32_t current = next;
        ObjectBase *const settler = CObjectList::Instance()[current];
        if (settler->HasFlag(ObjectFlags::SettlerGoal)) {
            const uint16_t settlerTile = game::map::Landscape::Get().TileIds()[settler->CellIndex()];
            if (game::map::TileRecord::At(settlerTile).EcoSector() == sector) {
                const uint32_t a = static_cast<uint32_t>(static_cast<int>(vehicle->pos));
                const uint32_t b = static_cast<uint32_t>(static_cast<int>(settler->pos));
                const uint32_t distance = static_cast<uint32_t>(game::map::HexDistance(
                    static_cast<int>(a & 0xFFFFu) - static_cast<int>(b & 0xFFFFu),
                    (static_cast<int>(a) >> 16) - (static_cast<int>(b) >> 16)));
                if (distance < bestDistance) {
                    best = current;
                    bestDistance = distance;
                }
            }
        }
        next = static_cast<MovingEntity *>(settler)->nextListId;
    } while (next != 0);
    if (best == 0)
        return 0;

    ObjectBase *const taken = CObjectList::Instance()[best];
    taken->RemoveFlag(ObjectFlags::SettlerGoal);
    if (static_cast<int>(player) == game::CPlayerManager::LocalPlayer())
        game::CInputProcessor::Instance().RemoveId(static_cast<int>(best));

    game::tasks::CEntityEvent event;
    event.event = 0x18;
    event.type = 0;
    event.data0 = static_cast<int>(vehicleId);
    event.data1 = 0;
    event.data2 = 0;
    taken->ReceiveEvent(&event);
    return best;
}

} /* namespace game::simulation */

uint32_t CC_THISCALL S4R_CSettlers_TakeNearestForVehicle(game::simulation::CSettlers *self, uint32_t vehicleId, uint32_t settlerClass)
{
    const uint32_t result = self->TakeNearestForVehicle(vehicleId, settlerClass);
    S4R_NO_TAIL_JUMP();
    return result;
}
