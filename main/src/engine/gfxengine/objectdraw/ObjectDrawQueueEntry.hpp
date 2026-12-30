/*
 * ObjectDrawQueueEntry.hpp - ObjectDrawQueueEntry: an entry that the third object draw appends to its caller's queue.
 */
#ifndef S4R_ENGINE_GFXENGINE_OBJECTDRAW_OBJECTDRAWQUEUEENTRY_HPP
#define S4R_ENGINE_GFXENGINE_OBJECTDRAW_OBJECTDRAWQUEUEENTRY_HPP

#include <stdint.h>

namespace engine::gfxengine::objectdraw {

/* GUESS: the names */
struct ObjectDrawQueueEntry {
    int32_t kind;    /* +0 -1: the single picture, -2: entry 20 of the +0xC8 group */
    int32_t x;       /* +4 */
    int32_t y;       /* +8 */
    uint32_t stream; /* +0x0C (kind -2: the stream of the entry) */
    uint32_t row;    /* +0x10 (kind -2: the row of the entry) */
    uint32_t shade;  /* +0x14 the shade factor, for kind -2 with the palette index in the high word */
};
static_assert(sizeof(ObjectDrawQueueEntry) == 0x18, "ObjectDrawQueueEntry size");

} /* namespace engine::gfxengine::objectdraw */

#endif
