/* game/MiniMapColor.hpp - MiniMapColor */
#ifndef S4R_GAME_MINIMAPCOLOR_HPP
#define S4R_GAME_MINIMAPCOLOR_HPP

#include <stdint.h>

namespace game {

/* one colour as the graphics engine reads it: three dwords */
struct MiniMapColor {
    uint32_t c[3];
};

} /* namespace game */

#endif
