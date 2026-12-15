/**
 * @file CBuildingLists.cpp
 * @brief CBuildingLists
 * @details
 *   CBuildingLists (CBuildingLists.hpp): FirstObject (0x426020), and the building pool of the shared table (its block pool header at 0x6E4F80, a util::BlockPool): the alloc 0x41EF40 (`AllocBlock`: the "Sizes mismatch." check, refill and debug mark through BlockPool::Refill and BlockPool::Mark) and the free 0x41EFB0 (`FreeBlock`: the debug check 0x588910, kept original, then the head of the free list). Checked: build, checkrets (1154 hooks, 0 mismatches), Romans 1 seed trace identical with the six hooks left out (7 of 7 lines); the hit log shows the alloc 19 times in a Romans 1 run (the buildings).
 */

/* CBuildingLists.cpp - CBuildingLists (CBuildingLists.hpp): FirstObject 0x426020, and the building pool's alloc 0x41EF40 and free 0x41EFB0.
   The pool is the block pool at 0x6E4F80 (the same code as the deco pool, util::BlockPool, with another pool). */
#include "s4.h"
#include "game/CBuildingLists.hpp"
#include "game/map/HexDistance.hpp"
using game::simulation::CBuildingLists;

/* 0x426020 */
int CBuildingLists::FirstObject(int player, int kind)
{
    return (int)first[player][kind];
}

/* 0x428BE0 (thiscall, two stack arguments; ret 8): the packed position is (y << 16) + x; each hall record is a MapPosition.
   The first hall within HexDistance below 25 of the position ends the scan with true. The player index is not checked, as in the original. */
bool CBuildingLists::HasManakopterHallWithin(int packed, int player)
{
    int count = manakopterHallCount[player];
    if (count <= 0)
        return false;
    int px = packed & 0xFFFF;
    int py = packed >> 16;
    for (int i = 0; i < count; i++) {
        const game::map::MapPosition &hall = manakopterHalls[player][i];
        int distance = game::map::HexDistance(hall.X() - px, hall.Y() - py);
        if (distance < 25)
            return true;
    }
    return false;
}

/* 0x41EF40 (cdecl, one argument: the size; ret 0): see CBuildingLists.hpp. The debug mark returns the pointer that
   BlockPool::Mark gives back, as the original does. */
void *CBuildingLists::AllocBlock(int size)
{
    return Instance().pool.AllocBlock(size);
}

/* 0x41EFB0 (cdecl, one argument: the block; ret 0): see CBuildingLists.hpp. The block goes to the head of the free list; the next
   pointer is the block's first dword. */
void CBuildingLists::FreeBlock(void *block)
{
    Instance().pool.FreeBlock(block);
}

int CC_THISCALL S4R_CBuildingLists_FirstObject(CBuildingLists *self, int player, int kind) { return self->FirstObject(player, kind); }

bool CC_THISCALL S4R_CBuildingLists_HasManakopterHallWithin(CBuildingLists *self, int packed, int player) { return self->HasManakopterHallWithin(packed, player); }

void *CC_CDECL S4R_CBuildingLists_AllocBlock(int size) { return CBuildingLists::AllocBlock(size); }

void CC_CDECL S4R_CBuildingLists_FreeBlock(void *block) { CBuildingLists::FreeBlock(block); }
