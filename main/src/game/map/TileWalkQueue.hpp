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

    /* the layout fields are public so the offset check below can name them */
    uint8_t pad_[0xC];
    uint8_t count_;
};

static_assert(offsetof(TileWalkQueue, count_) == 0xC, "TileWalkQueue::count_ must sit at +0xC");

} // namespace game::map

CC_THISCALL game::map::TileWalkQueue *S4R_TileWalkQueue_Reset(void *self);
CC_CDECL game::map::TileWalkQueue *S4R_TileWalkQueue_ResetInstance();

#endif
