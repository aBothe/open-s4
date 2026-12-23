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

#include "game/map/TileRecord.hpp"
#include "game/map/Landscape.hpp"
#include "s4.h"
#include "game/simulation/CSettlers.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/roles/GoalTable.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/ecosector/CEcoSector.hpp"
#include "game/tasks/CEntityEvent.hpp"
#include "game/EntityConstants.hpp"
#include "game/CPlayerManager.hpp"
#include "CInputProcessor.hpp"
#include "game/roles/piles/PileConstants.hpp"
#include "game/CHJBMgr.hpp"
#include "game/statistics/CStatistic.hpp"

namespace game::simulation {

namespace {

/* the neighbour offsets: pairs of signed bytes, 4 bytes per step (the y byte at ebx-1, the x byte at ebx) */
#define CELL_OFFSET_TABLE_BEGIN ((const int8_t *)0x0066E6ED)
#define CELL_OFFSET_TABLE_END   ((const int8_t *)0x0066F68D)
/* a word per cell: the object id that occupies it (0x681E08) */
/* a word per cell: the record index of the cell (0x681DFC) */

}

/* 0x455660 (thiscall, three arguments; ret 0xC) */
bool CSettlers::Report(int id, int x, int y)
{
    const int width = (game::map::Landscape::Get().Size());
    for (const int8_t *p = CELL_OFFSET_TABLE_BEGIN; p < CELL_OFFSET_TABLE_END; p += 4) {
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
   local, and no destructor runs on the normal path. Bug of the original kept: a settler id whose object is not of kind 1 gives
   a null object here (the original reads its +0x14 at address 0x14: a crash). */
uint32_t CSettlers::ReleaseSettlerToBuilding(uint32_t buildingId, uint32_t settlerId)
{
    game::simulation::ObjectBase *const candidate = CObjectList::Instance()[settlerId];
    game::simulation::ObjectBase *const settler =
        (candidate != nullptr && static_cast<uint8_t>(candidate->kind) == 1) ? candidate : nullptr;
    settler->RemoveFlag(ObjectFlags::SettlerGoal);
    if (static_cast<int>(settler->Player()) == game::CPlayerManager::LocalPlayer())
        game::CInputProcessor::Instance().RemoveId(static_cast<int>(settlerId));
    settler->ReleaseIdInManager();
    /* 0x454700 (thiscall: the settler in ecx, the building's id as the argument; ret 4; not rebuilt) */
    ((void (CC_THISCALL *)(void *, uint32_t))0x00454700)(settler, buildingId);
    game::tasks::CEntityEvent event = {ENTITY_EVENT_VTBL, 1, 0, static_cast<int>(buildingId), 0, 0};
    return ((uint32_t (CC_THISCALL *)(void *, void *))VFUNC(settler, 20))(settler, &event);
}

/* 0x454AF0 (thiscall, no arguments; ret 0): the three grids (+0x1C, +0x988, +0x12F4, 603 dwords each, back to back) are zeroed;
   then virtual slot 5 (+0x14) of the CHJBMgr object at the global 0x629BCC runs with that object as ecx. */
void CSettlers::ClearGrids()
{
    __builtin_memset(grids, 0, sizeof(grids));
    void *mgr = static_cast<void *>(game::CHJBMgr::Current());
    ((void (CC_THISCALL *)(void *))VFUNC(mgr, 5))(mgr);
}

/* 0x455570 (thiscall, one stack argument: the object id; ret 4): see CSettlers.hpp. The object's +0x64 is read as a role for every
   type (the original does the same); the role's slot 18 answers 0x12 to block the AddToWord24 step. */
void CSettlers::ReleaseById(unsigned id)
{
    game::simulation::ObjectBase *const obj = CObjectList::Instance()[id];
    const unsigned player = obj->playerAndRace >> 4;
    const unsigned type = obj->type;
    if (type < 0x43u) {
        if (obj->FlagClass() != 0) {
            UnlinkFromGrid(obj);
        } else {
            const unsigned cell = obj->CellIndex();
            const uint16_t tileWord = GAME_VAR(uint16_t *, 0x00681DFC)[cell];
            const unsigned sectorIndex = game::map::TileRecord::At(tileWord).EcoSector();
            if (sectorIndex > 0u) {
                game::ecosector::CEcoSector *const sector =
                    reinterpret_cast<game::ecosector::CEcoSector *const *>(0x007798A4u)[sectorIndex];
                if (static_cast<unsigned>(sector->owner) == player) {
                    if (obj->HasFlag(ObjectFlags::InCellList))
                        sector->Remove(id);
                    /* the role at +0x64 and its virtual slot 18 (+0x48) */
                    void *const role = *reinterpret_cast<void **>(reinterpret_cast<uint8_t *>(obj) + 0x64);
                    void **const roleVtbl = *reinterpret_cast<void ***>(role);
                    const uint32_t roleAnswer =
                        reinterpret_cast<uint32_t (CC_THISCALL *)(void *)>(roleVtbl[18])(role);
                    if (roleAnswer != 0x12u && obj->HasNoFlag(ObjectFlags::RoleFirst) && (obj->HasNoFlag(ObjectFlags::Held) || obj->HasFlag(ObjectFlags::Bit28))) {
                        sector->AddToWord24(static_cast<int>(type), -1);
                        obj->RemoveFlag(ObjectFlags::Bit28);
                    }
                }
            }
        }
        UncountSettler(player, type);
    }
    --settlerCount;
    if (GAME_VAR(int32_t, 0x00629BC8) == static_cast<int32_t>(id))
        GAME_VAR(int32_t, 0x00629BC8) = 0;
}

namespace {

/* the two list words of an object (MovingEntity's previousListId at +0x28 and nextListId at +0x2A), read at the same offsets on any
   object: the original does the same for every type; a null object is written at the offset (a crash, as the original) */
uint16_t &PreviousListId(const void *object)
{
    return *reinterpret_cast<uint16_t *>(reinterpret_cast<uintptr_t>(object) + 0x28u);
}

uint16_t &NextListId(const void *object)
{
    return *reinterpret_cast<uint16_t *>(reinterpret_cast<uintptr_t>(object) + 0x2Au);
}

}

/* 0x455370 (thiscall, six stack arguments; ret 0x18; returns left at every exit: the eax the caller 0x47FC02 returns on).
   The loop runs while left is not 0 and the offset is below 0x681F6D; each offset is 4 bytes (dx at -1, dy at 0). */
uint32_t CSettlers::PlaceOrder(int x, int y, int player, int kind, int left, int addCount)
{
    const int8_t *offset = reinterpret_cast<const int8_t *>(0x0066E6EDu);
    const uintptr_t end = 0x00681F6Du;
    for (; reinterpret_cast<uintptr_t>(offset) < end && left != 0; offset += 4) {
        const int width = GAME_VAR(int32_t, 0x006829A8);   /* read again after each AddSettler, as the original does */
        const int nx = x + offset[-1];
        const int ny = y + offset[0];
        if (static_cast<unsigned>(nx) < static_cast<unsigned>(width) && static_cast<unsigned>(ny) < static_cast<unsigned>(width)) {
            const int cell = width * ny + nx;
            if (GAME_VAR(uint16_t *, 0x00681E08)[cell] == 0 && (GAME_VAR(uint8_t *, 0x00681CF0)[cell] & 0x39u) == 0) {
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
    /* the statistics object takes the event back: 0x4B90B0 (thiscall on 0x795938, two arguments: player, kind; ret 8; not rebuilt) */
    ((void (CC_THISCALL *)(void *, unsigned, unsigned))0x004B90B0)(&game::statistics::CStatistic::Instance(), player, kind);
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

    const uint16_t word28 = PreviousListId(obj);
    const uint16_t word2A = NextListId(obj);
    if (word28 == 0) {
        grids[0][index] = word2A;
    } else {
        ObjectBase *neighbour = CObjectList::Instance()[word28];
        if (neighbour == nullptr || static_cast<uint8_t>(neighbour->kind) != 1)
            neighbour = nullptr;
        NextListId(neighbour) = word2A;
    }
    if (word2A != 0) {
        ObjectBase *neighbour = CObjectList::Instance()[word2A];
        if (neighbour == nullptr || static_cast<uint8_t>(neighbour->kind) != 1)
            neighbour = nullptr;
        PreviousListId(neighbour) = word28;
    }
    PreviousListId(obj) = 0;
    NextListId(obj) = 0;
}

/* 0x457F10 (stdcall, three stack arguments; ret 0xC; returns bool). The count is the word at 0x66E5FA, inclusive: count + 1 offsets. */
bool CSettlers::FindSettlerCell(int *x, int *y, int sector)
{
    if (sector <= 0)
        return false;
    const int width = GAME_VAR(int32_t, 0x006829A8);
    const int xv = *x;
    const int yv = *y;
    const int count = *reinterpret_cast<const uint16_t *>(0x0066E5FAu);
    int i = 0;
    while (i <= count) {
        const int8_t *offset = reinterpret_cast<const int8_t *>(0x0066E6EDu) + 4 * i;
        const int nx = xv + offset[-1];
        const int ny = yv + offset[0];
        ++i;
        if (static_cast<unsigned>(nx) < static_cast<unsigned>(width) && static_cast<unsigned>(ny) < static_cast<unsigned>(width)) {
            const int cell = width * ny + nx;
            if ((GAME_VAR(uint8_t *, 0x00681CF0)[cell] & 0x21u) == 0 && GAME_VAR(uint16_t *, 0x00681E08)[cell] == 0) {
                const uint32_t owner = GAME_VAR(uint16_t *, 0x009A4124)[cell];
                const uint32_t record = *reinterpret_cast<const uint32_t *>(0x009040FCu + 20u * owner);
                if ((record >> 16) == static_cast<uint32_t>(sector)) {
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
