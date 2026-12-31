/* game/MiniMapColor.hpp - MiniMapColor */
#pragma once

#include <stdint.h>

namespace game {

/* one colour as the graphics engine reads it: three dwords */
struct MiniMapColor {
    uint32_t c[3];
};

} /* namespace game */
