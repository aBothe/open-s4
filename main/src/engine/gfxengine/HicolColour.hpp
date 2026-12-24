/*
 * HicolColour.hpp - colours as 16-bit pixels of GfxEngine.dll (the export ConvertRgbToHicol).
 */
#ifndef S4R_ENGINE_GFXENGINE_HICOLCOLOUR_HPP
#define S4R_ENGINE_GFXENGINE_HICOLCOLOUR_HPP

#include "s4.h"

namespace engine::gfxengine {

class HicolColour {
public:
    /* 555: ((r << 5) + g) << 5 + b; 565: ((r << 6) + g) << 5 + b, the channels scaled to 5 or 6 bits */
    static uint16_t FromRgb(int32_t r, int32_t g, int32_t b);
    static float FiveBitScale() { return GAME_VAR(float, 0x18C331A4); }     /* 31/255 */

private:
    static float SixBitScale() { return GAME_VAR(float, 0x18C331A0); }      /* 63/255 */
    static uint32_t ScaleChannel(int32_t v, float k);
};

} /* namespace engine::gfxengine */

#endif
