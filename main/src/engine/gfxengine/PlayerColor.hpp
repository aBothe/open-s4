/*
 * PlayerColor.hpp - a player colour as IGfxEngine::SetPlayerColor takes it: three dwords.
 */
#pragma once

#include <stdint.h>

namespace engine::gfxengine {

struct PlayerColor {
    uint32_t red;    /* the names follow the bit positions PlayerShadeTable gives the three values */
    uint32_t green;
    uint32_t blue;
};
static_assert(sizeof(PlayerColor) == 0xC, "PlayerColor is three dwords");

} /* namespace engine::gfxengine */
