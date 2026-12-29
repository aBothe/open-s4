/*
 * ShadeFormat.hpp - the 16-bit pixel format of the player colour shades (returned by 0x18C0DE80).
 */
#ifndef S4R_ENGINE_GFXENGINE_SHADEFORMAT_HPP
#define S4R_ENGINE_GFXENGINE_SHADEFORMAT_HPP

#include <stdint.h>

namespace engine::gfxengine {

enum class ShadeFormat : int32_t {
    Rgb565 = 0,
    Rgb555 = 1,   /* the colour class (0x18C39024) is 1 */
    Argb4444 = 2  /* the device's byte +0x6F5 is set */
};

} /* namespace engine::gfxengine */

#endif
