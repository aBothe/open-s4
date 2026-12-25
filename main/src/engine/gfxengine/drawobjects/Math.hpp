/*
 * Math.hpp - x87 expressions that several pieces of DrawObjects share.
 */
#ifndef S4R_ENGINE_GFXENGINE_DRAWOBJECTS_MATH_HPP
#define S4R_ENGINE_GFXENGINE_DRAWOBJECTS_MATH_HPP

#include "engine/gfxengine/GfxConstants.hpp"
#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "engine/gfxengine/MapViewGeometry.hpp"

namespace engine::gfxengine::drawobjects {

/* fild byte; fmul [0x18C3A508]; fmul [0x18C337B8]; fmul [0x18C3345C]; fistp (the screen height of a cell height) */
inline int32_t HeightOffset(uint8_t height)
{
    int32_t value = height;
    int64_t result;
    __asm__ __volatile__("fildl %1\n\tfmuls _S4R_viewWidthFloat\n\tfmuls %2\n\tfmuls %3\n\tfistpll %0"
                         : "=m"(result) : "m"(value), "m"(constants::kScale165), "m"(constants::kThirtySecond) : "st");
    return static_cast<int32_t>(result);
}

} /* namespace engine::gfxengine::drawobjects */

#endif
