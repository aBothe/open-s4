/*
 * Math.hpp - x87 expressions that several pieces of DrawObjects share.
 */
#pragma once

#include "engine/gfxengine/ChopArithmetic.hpp"
#include "engine/gfxengine/GfxConstants.hpp"
#include <stddef.h>
#include <stdint.h>
#include "engine/gfxengine/MapViewGeometry.hpp"

namespace engine::gfxengine::drawobjects {

/* fild byte; fmul [0x18C3A508]; fmul [0x18C337B8]; fmul [0x18C3345C]; fistp (the screen height of a cell height) */
inline int32_t HeightOffset(uint8_t height)
{
    const int32_t value = height;
    /* each product is one 24-bit step (chop under the game's control word), in the listing's order; then the fistp */
    const float first = ChopMultiply(value, MapViewGeometry::ViewWidthFloat());
    const float second = ChopMultiply(first, constants::kScale165);
    const float third = ChopMultiply(second, constants::kThirtySecond);
    return static_cast<int32_t>(__builtin_llrint(static_cast<double>(third)));
}

} /* namespace engine::gfxengine::drawobjects */
