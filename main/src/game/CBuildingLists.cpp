/**
 * @file CBuildingLists.cpp
 * @brief CBuildingLists: the building lists of the shared table at 0x6E4F80
 * @details
 *   Functions: FirstObject (0x426020). FirstFor (0x508AF0, cdecl, player and kind): FirstObject on the object at
 *   0x6E4F80; callers are CAIDarkTribePlayerAI and the recruitment tick. CountOf (0x4261D0, thiscall, three stack
 *   arguments, ret 0xC): mode 0 the under-construction count, 1 the finished count, 2 the sum, else 0; fixed after the
 *   HUD showed +XX counts. CountFor (0x508AD0, cdecl wrapper on the object at 0x6E4F80). HasManakopterHallWithin
 *   (0x428BE0, thiscall, ret 8): true when a manakopter hall of the player is within HexDistance below 25.
 *   The block pool that the building objects use: alloc 0x41EF40 (AllocBlock: the "Sizes mismatch." check, refill and
 *   debug mark through BlockPool::Refill and BlockPool::Mark) and free 0x41EFB0 (FreeBlock: the debug check 0x588910,
 *   kept original, then the head of the free list).
 *   Verification: build; checkrets 0 mismatches; Romans 1 seed traces identical with the hooks left out (7 of 7 lines);
 *   the alloc was hit 19 times in a Romans 1 run (the buildings). CountOf and CountFor: the AI test map hits 186769 and
 *   2958 times. FirstFor and HasManakopterHallWithin: no runtime hit seen (HasManakopterHallWithin is not confirmed as
 *   hit in a run; romans1 seed A/B identical with it skipped).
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

/* 0x4261D0 (thiscall, three stack arguments; ret 0xC): the under-construction count (mode 0), the finished count (mode 1) or the sum of both
   counts (mode 2) of the player and kind; 0 for another mode. The player and kind are not checked, as in the original. */
int32_t CBuildingLists::CountOf(int player, int kind, int mode)
{
    switch (mode) {
    case 0:
        return counts[player][kind].underConstruction;
    case 1:
        return counts[player][kind].finished;
    case 2:
        return counts[player][kind].underConstruction + counts[player][kind].finished;
    default:
        return 0;
    }
}

/* 0x508AD0 (cdecl, three arguments; ret 0): the same as CountOf on the object at 0x6E4F80 */
uint32_t CBuildingLists::CountFor(uint32_t player, uint32_t kind, uint32_t mode)
{
    return static_cast<uint32_t>(Instance().CountOf(static_cast<int>(player), static_cast<int>(kind), static_cast<int>(mode)));
}

/* 0x508AF0 (cdecl, two arguments; ret 0): FirstObject on the object at 0x6E4F80 */
uint32_t CBuildingLists::FirstFor(uint32_t player, uint32_t kind)
{
    return static_cast<uint32_t>(Instance().FirstObject(static_cast<int>(player), static_cast<int>(kind)));
}

/* 0x428BE0 (thiscall, two stack arguments; ret 8): the packed position is (y << 16) + x; each hall record is a MapPosition.
   The first hall within HexDistance below 25 of the position ends the scan with true. The player index is not checked, as in the original. */
bool CBuildingLists::HasManakopterHallWithin(int packed, int player)
{
    int count = manakopterHallCount[player];
    if (count <= 0)
        return false;
    const game::map::MapPosition packedAt(packed);
    int px = packedAt.X();
    int py = packedAt.Y();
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

/* 0x4261D0 */
int32_t CC_THISCALL S4R_CBuildingLists_CountOf(CBuildingLists *self, int player, int kind, int mode) { return self->CountOf(player, kind, mode); }

/* 0x508AD0 */
uint32_t CC_CDECL S4R_CBuildingLists_CountFor(uint32_t player, uint32_t kind, uint32_t mode) { return CBuildingLists::CountFor(player, kind, mode); }

/* 0x508AF0 */
uint32_t CC_CDECL S4R_CBuildingLists_FirstFor(uint32_t player, uint32_t kind) { return CBuildingLists::FirstFor(player, kind); }
