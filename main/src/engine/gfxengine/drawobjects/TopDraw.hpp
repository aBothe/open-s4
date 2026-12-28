/*
 * TopDraw.hpp - an entry of the items drawn on top of everything (stack array at ebp-0x6498, count ebp-0x60).
 */
#ifndef S4R_ENGINE_GFXENGINE_DRAWOBJECTS_TOPDRAW_HPP
#define S4R_ENGINE_GFXENGINE_DRAWOBJECTS_TOPDRAW_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"

namespace engine::gfxengine::drawobjects {

struct TopDraw {
    uint32_t stream; /* +0: ObjectRecord::stream at the time of queueing */
    uint32_t xy;     /* +4: (y << 16) + x */
    uint32_t data;   /* +8: ObjectRecord::data */
    uint32_t shadeFactor; /* +0xC */
};
static_assert(sizeof(TopDraw) == 16, "TopDraw size");

} /* namespace engine::gfxengine::drawobjects */

#endif
