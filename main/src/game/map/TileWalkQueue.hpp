/* game/map/TileWalkQueue.hpp - the fixed object at 0x903E10 that the tile walk (0x51FB90) uses as its queue. The owner class is
   not named in the original; the class name is a guess after its job. Layout as read from 0x51FAC0: a count byte at +0xC, and
   0x90 dwords from +0xD on, which Reset fills with -1. */
#ifndef S4R_GAME_MAP_TILEWALKQUEUE_HPP
#define S4R_GAME_MAP_TILEWALKQUEUE_HPP

#include "msvc6.h"

namespace game::map {

class TileWalkQueue {
public:
    /* the queue object at 0x903E10 */
    static TileWalkQueue *Instance() { return reinterpret_cast<TileWalkQueue *>(0x00903E10u); }

    /* 0x51FAC0 (thiscall, no stack arguments; returns this in eax): the count byte at +0xC becomes zero and the 0x90 dwords
       from +0xD on become -1. */
    TileWalkQueue *Reset();

    /* 0x51FB80 (cdecl, no arguments; returns the object in eax): Reset on Instance(). */
    static TileWalkQueue *ResetInstance();

    /* 0x51FAE0 (thiscall, two stack arguments, ret 8): a is the x of the walk (the low word of its position), b the y (the
       high word). It stores the entry of the 16x16 block that holds the position: with bx = (b & ~0xF) - 1 and ax = (a & ~0xF) - 1,
       key = (bx << 16) + ax at +0, the cell index W * bx + ax at +4 (W = the dword at 0x9A4134, the same W * y + x as the walk),
       and the local index 32 * (b - bx) - ax + a at +8. Then it sets the dword at +0xD + 4 * count to -1 and advances the count
       byte; the count goes back to zero after 0x90 entries (count 0x8F -> 0). The meaning of the local index and of the -1 slots
       is not settled; see the open points. */
    void Push(uint32_t a, uint32_t b);

    /* the layout fields are public so the offset checks below can name them */
    uint32_t key_;
    uint32_t cell_;
    uint32_t local_;
    uint8_t count_;
};

static_assert(offsetof(TileWalkQueue, key_) == 0, "TileWalkQueue::key_ must sit at +0");
static_assert(offsetof(TileWalkQueue, cell_) == 4, "TileWalkQueue::cell_ must sit at +4");
static_assert(offsetof(TileWalkQueue, local_) == 8, "TileWalkQueue::local_ must sit at +8");
static_assert(offsetof(TileWalkQueue, count_) == 0xC, "TileWalkQueue::count_ must sit at +0xC");

} // namespace game::map

CC_THISCALL game::map::TileWalkQueue *S4R_TileWalkQueue_Reset(void *self);
CC_CDECL game::map::TileWalkQueue *S4R_TileWalkQueue_ResetInstance();
CC_THISCALL void S4R_TileWalkQueue_Push(void *self, uint32_t a, uint32_t b);

#endif
