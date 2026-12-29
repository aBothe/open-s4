/*
 * PlayerColor.hpp - a player colour as IGfxEngine::SetPlayerColor takes it: three dwords.
 */
#ifndef S4R_ENGINE_GFXENGINE_PLAYERCOLOR_HPP
#define S4R_ENGINE_GFXENGINE_PLAYERCOLOR_HPP

#include <stdint.h>

namespace engine::gfxengine {

struct PlayerColor {
    uint32_t red;    /* the names follow the bit positions PlayerShadeTable gives the three values */
    uint32_t green;
    uint32_t blue;
};
static_assert(sizeof(PlayerColor) == 0xC, "PlayerColor is three dwords");

} /* namespace engine::gfxengine */

#endif
