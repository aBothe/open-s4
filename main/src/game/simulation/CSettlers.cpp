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
 *   PlaceOrder (0x455370) is still original and is called through the class.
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
    settler->flags = static_cast<game::simulation::ObjectFlags>(static_cast<uint32_t>(settler->flags) & ~0x2000u);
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
        if ((static_cast<uint32_t>(obj->flags) & 0xFu) != 0u) {
            ((void (CC_THISCALL *)(void *, void *))0x004557C0)(this, obj);
        } else {
            const unsigned cell = obj->CellIndex();
            const uint16_t tileWord = GAME_VAR(uint16_t *, 0x00681DFC)[cell];
            const unsigned sectorIndex = game::map::TileRecord::At(tileWord).EcoSector();
            if (sectorIndex > 0u) {
                game::ecosector::CEcoSector *const sector =
                    reinterpret_cast<game::ecosector::CEcoSector *const *>(0x007798A4u)[sectorIndex];
                if (static_cast<unsigned>(sector->owner) == player) {
                    if ((static_cast<uint32_t>(obj->flags) & 0x40u) != 0u)
                        sector->Remove(id);
                    /* the role at +0x64 and its virtual slot 18 (+0x48) */
                    void *const role = *reinterpret_cast<void **>(reinterpret_cast<uint8_t *>(obj) + 0x64);
                    void **const roleVtbl = *reinterpret_cast<void ***>(role);
                    const uint32_t roleAnswer =
                        reinterpret_cast<uint32_t (CC_THISCALL *)(void *)>(roleVtbl[18])(role);
                    const uint32_t flags = static_cast<uint32_t>(obj->flags);
                    if (roleAnswer != 0x12u && (flags & 0x80u) == 0u && ((flags & 0x8000u) == 0u || (flags & 0x10000000u) != 0u)) {
                        sector->AddToWord24(static_cast<int>(type), -1);
                        obj->flags = static_cast<game::simulation::ObjectFlags>(static_cast<uint32_t>(obj->flags) & ~0x10000000u);
                    }
                }
            }
        }
        ((void (CC_THISCALL *)(void *, unsigned, unsigned))0x004558A0)(this, player, type);
    }
    --settlerCount;
    if (GAME_VAR(int32_t, 0x00629BC8) == static_cast<int32_t>(id))
        GAME_VAR(int32_t, 0x00629BC8) = 0;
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
