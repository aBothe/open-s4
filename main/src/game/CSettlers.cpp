/**
 * @file CSettlers.cpp
 * @brief CSettlers (guess: no RTTI; the settler manager at 0x72C450): Report (0x455660) and the Lookup thunk (0x455720)
 * @details
 *   Report (0x455660, thiscall, id, x, y; ret 0xC, hooked): searches the 1000-entry neighbour table at 0x66E6ED (pairs of signed bytes, x then y, 4 bytes a step) for the first free cell (inside the square map, no id in the cell word 0x681E08, the record of the cell at 0x681DFC with a non-zero low word in the record table at 0x9040FC, 20 bytes a record). The id goes into the cell, the settler (CObjectList::Instance()[id]) gets pos = (x << 16) + y, and it sends its own goal (GoalTable::SendOwnGoal, rebuilt). Boundary (original): none (the goal send is rebuilt). Note: the packed pos here is (x << 16) + y, while ObjectBase.hpp names x in bits 4..15 and y in 20..31: one of the two is wrong and is not yet settled. The x and y arguments were swapped in the first commit (fixed: nx = y + byte at ebx, ny = x + byte at ebx-1).
 *   Lookup (0x455720, thiscall, a, b; ret 8, hooked): the dword at this + 0x1C + (67 * a + b) * 4; inline in the header, the thunk is here.
 */

#include "s4.h"
#include "game/CSettlers.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/roles/GoalTable.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/CObjectList.hpp"

namespace game::simulation {

namespace {

/* the neighbour offsets: pairs of signed bytes, 4 bytes per step (the y byte at ebx-1, the x byte at ebx) */
#define CELL_OFFSET_TABLE_BEGIN ((const int8_t *)0x0066E6ED)
#define CELL_OFFSET_TABLE_END   ((const int8_t *)0x0066F68D)
/* a word per cell: the object id that occupies it (0x681E08) */
#define CELL_OBJECT_IDS         GAME_VAR(uint16_t *, 0x00681E08)
/* a word per cell: the record index of the cell (0x681DFC) */
#define CELL_RECORD_IDS         GAME_VAR(uint16_t *, 0x00681DFC)
/* the record table: 20 bytes per record; its dword at +4 is the one the check reads (low 16 bits) */
#define RECORD_TABLE_DWORD_1    ((uint32_t *)0x009040FC)

}

/* the settler block pool's take (see the header) */
void *CSettlers::AllocBlock()
{
    if (pool.freeHead == nullptr)
        pool.Refill();
    void *block = pool.freeHead;
    pool.freeHead = *static_cast<void **>(block);
    if (pool.debug != 0) {
        void *local = block;
        return reinterpret_cast<void *>(static_cast<intptr_t>(pool.Mark(&local)));
    }
    return block;
}

/* the settler block pool's give (see the header) */
void CSettlers::FreeBlock(void *block)
{
    void *local = block;
    if (pool.debug != 0)
        pool.Unmark(&local);
    *static_cast<void **>(local) = pool.freeHead;
    pool.freeHead = local;
}

/* 0x455660 (thiscall, three arguments; ret 0xC) */
bool CSettlers::Report(int id, int x, int y)
{
    const int width = ROLE_MAP_SIZE;
    for (const int8_t *p = CELL_OFFSET_TABLE_BEGIN; p < CELL_OFFSET_TABLE_END; p += 4) {
        /* the original's pairing: the second argument (x) with the byte at ebx-1, the third (y) with the byte at ebx */
        const int nx = y + p[0];  /* the y argument, the byte at ebx */
        const int ny = x + p[-1]; /* the x argument, the byte at ebx-1 */
        /* both must be inside the square map (the unsigned compare also refuses negative values) */
        if (static_cast<unsigned>(nx) >= static_cast<unsigned>(width) || static_cast<unsigned>(ny) >= static_cast<unsigned>(width)) {
            continue;
        }
        const int cell = width * nx + ny;
        if (CELL_OBJECT_IDS[cell] != 0) {
            continue;
        }
        const uint32_t record = CELL_RECORD_IDS[cell];
        if ((RECORD_TABLE_DWORD_1[record * 5] & 0xFFFF) == 0) {
            continue;
        }
        /* the first free cell: the id goes into the cell, the settler's position is set and it sends its goal */
        CELL_OBJECT_IDS[cell] = static_cast<uint16_t>(id);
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
