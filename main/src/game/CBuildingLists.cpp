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
#include "game/CObjectList.hpp"
#include "game/objects/CBuilding.hpp"
using game::simulation::CBuildingLists;

/* 0x426020 */
int CBuildingLists::FirstObject(int player, int kind)
{
    return (int)first[player][kind];
}

namespace {

/* the object table 0x738A4C: the object of each id (id 0 is none) */
uint8_t *ObjectOfId(uint32_t id)
{
    return *reinterpret_cast<uint8_t *const *>(0x00738A4C + 4 * id);
}

} /* namespace */

/* 0x426090 (thiscall, two stack arguments: the player and the kind; ret 8): NextObject. See the header. The cursor takes the next id of
   the object it holds when that object is a building of kind 8; otherwise, and at the end of the chain, the first object. */
uint8_t *CBuildingLists::NextObject(int player, int kind)
{
    const uint32_t head = cursor[player][kind];
    uint8_t *obj = ObjectOfId(head);
    uint32_t next = 0;
    if (obj != nullptr && obj[0xA] == 8)
        next = *reinterpret_cast<const uint16_t *>(obj + 0x2A);
    cursor[player][kind] = next;
    if (next == 0)
        cursor[player][kind] = first[player][kind];
    const uint32_t current = cursor[player][kind];
    return current != 0 ? ObjectOfId(current) : nullptr;
}

/* 0x426040 (thiscall, two stack arguments: the player and the kind; ret 8): CurrentObject. See the header. */
uint8_t *CBuildingLists::CurrentObject(int player, int kind)
{
    if (cursor[player][kind] == 0)
        NextObject(player, kind);
    const uint32_t current = cursor[player][kind];
    return current != 0 ? ObjectOfId(current) : nullptr;
}

uint8_t *CC_THISCALL S4R_CBuildingLists_NextObject(CBuildingLists *self, int player, int kind)
{
    uint8_t *result = self->NextObject(player, kind);
    S4R_NO_TAIL_JUMP();
    return result;
}

uint8_t *CC_THISCALL S4R_CBuildingLists_CurrentObject(CBuildingLists *self, int player, int kind)
{
    uint8_t *result = self->CurrentObject(player, kind);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x426100 (thiscall, three stack arguments (player, kind, id), ret 0xC): puts the building id at the head of first[player][kind]
   (index player * 83 + kind, the table of kBuildingTypes kinds). The old head gets prev = id; the new building gets prev = 0 and
   next = the old head (0 when the list was empty); first[player][kind] = id. The leftover eax is not read by the two callers. */
void CBuildingLists::PushFront(int player, int kind, uint32_t id)
{
    game::simulation::CBuilding *building = static_cast<game::simulation::CBuilding *>(game::simulation::CObjectList::Instance()[id]);
    building->prevInList = 0;
    uint32_t &head = first[player][kind];
    if (head != 0) {
        game::simulation::CBuilding *old = static_cast<game::simulation::CBuilding *>(game::simulation::CObjectList::Instance()[head]);
        old->prevInList = static_cast<uint16_t>(id);
    }
    building->nextInList = static_cast<uint16_t>(head);
    head = id;
}

/* 0x426150 (thiscall, three stack arguments (player, kind, id), ret 0xC): takes the building id out of first[player][kind]. The
   previous building (or the list head when it has none) gets the next one; the next building gets the previous one; the
   building's own links are cleared. */
void CBuildingLists::TakeOut(int player, int kind, uint32_t id)
{
    game::simulation::CBuilding *building = static_cast<game::simulation::CBuilding *>(game::simulation::CObjectList::Instance()[id]);
    const uint16_t prev = building->prevInList;
    const uint16_t next = building->nextInList;
    if (prev != 0) {
        static_cast<game::simulation::CBuilding *>(game::simulation::CObjectList::Instance()[prev])->nextInList = next;
    } else {
        first[player][kind] = next;
    }
    if (next != 0) {
        static_cast<game::simulation::CBuilding *>(game::simulation::CObjectList::Instance()[next])->prevInList = prev;
    }
    building->nextInList = 0;
    building->prevInList = 0;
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

/* 0x4261D0 */
/* 0x426100 */
void CC_THISCALL S4R_CBuildingLists_PushFront(CBuildingLists *self, int player, int kind, uint32_t id)
{
    self->PushFront(player, kind, id);
    /* not a tail call: a jump at the end would hide this function's ret 0xC from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

/* 0x426150 */
void CC_THISCALL S4R_CBuildingLists_TakeOut(CBuildingLists *self, int player, int kind, uint32_t id)
{
    self->TakeOut(player, kind, id);
    /* not a tail call: a jump at the end would hide this function's ret 0xC from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

int32_t CC_THISCALL S4R_CBuildingLists_CountOf(CBuildingLists *self, int player, int kind, int mode) { return self->CountOf(player, kind, mode); }

/* 0x508AD0 */
uint32_t CC_CDECL S4R_CBuildingLists_CountFor(uint32_t player, uint32_t kind, uint32_t mode) { return CBuildingLists::CountFor(player, kind, mode); }

/* 0x508AF0 */
uint32_t CC_CDECL S4R_CBuildingLists_FirstFor(uint32_t player, uint32_t kind) { return CBuildingLists::FirstFor(player, kind); }
