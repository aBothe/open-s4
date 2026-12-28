/*
 * DelayedDraw.hpp - an object held back for a few cells (stack array at ebp-0x4498, indexed by the column map's byte).
 */
#ifndef S4R_ENGINE_GFXENGINE_DRAWOBJECTS_DELAYEDDRAW_HPP
#define S4R_ENGINE_GFXENGINE_DRAWOBJECTS_DELAYEDDRAW_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"

namespace engine::gfxengine::drawobjects {

struct DelayedDraw {
    uint32_t id; /* +0: the object id given to the object info callback */
    int32_t x;   /* +4 */
    int32_t y;   /* +8 */
    uint32_t shadeFactor; /* +0xC: the first argument of the slot 2 draw */
};
static_assert(sizeof(DelayedDraw) == 16, "DelayedDraw size");

} /* namespace engine::gfxengine::drawobjects */

#endif
