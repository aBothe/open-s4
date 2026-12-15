/* game/CSettlers.hpp - the settler manager at 0x72C450 (CSettlers is our name: no RTTI class; a guess from its contents). Its first
   member is the settlers' block pool (the same util::BlockPool as the animals', piles', buildings' and deco objects'); then come
   three tables of 9 x 67 dwords (the savegame writes them after the settler list, chunk 0xA1). The object is not constructed by
   the rebuild (it lives at its fixed address), so sizeof(CSettlers) is only a lower bound of the original's size. */
#ifndef S4R_CSETTLERS_HPP
#define S4R_CSETTLERS_HPP

#include "s4.h"
#include "msvc6.h"
#include "util/BlockPool.hpp"

namespace game::simulation {

class CSettlers {
public:
    static CSettlers &Instance() { return GAME_VAR(CSettlers, 0x0072C450); } /* the object at 0x72C450 */

    /* +0x00: the settlers' block pool (CSettler::AllocBlock / FreeBlock) */
    util::BlockPool pool;
    uint32_t dword18;                /* +0x18: not read by the rebuilt code */
    /* +0x1C, +0x988, +0x12F4: three tables of 9 rows x 67 columns (Lookup reads the first; the save writes all three) */
    uint32_t grids[3][9 * 67];

    /* 0x453640 / 0x4536B0 (CSettler::AllocBlock / FreeBlock): the pool discipline of the settler blocks. Take: an empty free list
       is refilled, the head is taken, and with the pool's debug flag the block is marked (BlockPool::Mark, the returned pointer
       is after the mark). Give: with the debug flag the block is checked first (BlockPool::Unmark moves the pointer back to the
       header), then it goes to the head of the free list (its first dword is the link to the next). */
    void *AllocBlock();
    void FreeBlock(void *block);

    /* 0x455660 (thiscall, three arguments: the settler's id, x, y; ret 0xC): searches the cells around (x, y) for a free cell with a
       record (the neighbour offset table 0x66E6ED..0x66F68D: pairs of signed bytes, x then y). In the first free cell the id is
       stored in the cell word table (0x681E08); the settler's position (+0x18) is set to the cell's packed value and the settler
       sends its own goal (GoalTable::SendOwnGoal). Returns true when a cell was found, false when none is free. */
    bool Report(int id, int x, int y);

    /* 0x455720 (thiscall, two arguments: a and b; ret 8): the dword of the first table at row a, column b (67 * a + b) */
    uint32_t Lookup(uint32_t a, uint32_t b) const { return grids[0][67 * a + b]; }

    /* 0x455370 (thiscall, six arguments; ret 0x18; still the original): the placement order of the big temple role */
    void PlaceOrder(int x, int y, int kind, int entryValue, int arg5, int arg6)
    {
        reinterpret_cast<void (CC_THISCALL *)(CSettlers *, int, int, int, int, int, int)>(0x00455370)(this, x, y, kind, entryValue, arg5, arg6);
    }
};

static_assert(offsetof(CSettlers, pool) == 0x00, "pool");
static_assert(offsetof(CSettlers, grids) == 0x1C, "grids");
static_assert(sizeof(CSettlers) == 0x1C + 3 * 9 * 67 * 4, "three grids of 9 x 67 dwords");

}

/* the hook entries (thiscall) */
bool CC_THISCALL S4R_CSettlers_Report(game::simulation::CSettlers *self, int id, int x, int y);
CC_THISCALL uint32_t S4R_CSettlers_Lookup(game::simulation::CSettlers *self, unsigned a, unsigned b);

#endif
