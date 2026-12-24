/*
 * SoftwareTriangle.hpp - the software triangle routine (SoftwareTriangle.cpp).
 */
#ifndef S4R_ENGINE_GFXENGINE_LANDSCAPE_SOFTWARETRIANGLE_HPP
#define S4R_ENGINE_GFXENGINE_LANDSCAPE_SOFTWARETRIANGLE_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine::gfxengine::landscape {

class SoftwareTriangle {
public:
    /* 0x18C2E8CB: cdecl, five stack arguments, preserves every register: three vertices, the texels, the shift */
    static void Draw(uint32_t vertex1, uint32_t vertex2, uint32_t vertex3, uint32_t texels, uint32_t shift);

    /* 0x18C2E810: cdecl, one stack argument (the format: 0x555 for 555, anything else 565). Copies the four masks of
     * the 555 or 565 format into 0x18CB8010..0x18CB8028 (the constants of the pixel conversion), then builds the x87
     * control word through the original 0x18C2FE1C. Preserves every register. */
    static void SetColourConstants(uint32_t format);

    /* the four masks of the pixel conversion, as SetColourConstants writes them (the names are GUESSES from the uses) */
    static uint64_t &MaskLow() { return GAME_VAR(uint64_t, 0x18CB8010); }      /* pand (mask) */
    static uint64_t &Multiplier() { return GAME_VAR(uint64_t, 0x18CB8018); }   /* pmaddwd (multiplier) */
    static uint64_t &MaskHigh() { return GAME_VAR(uint64_t, 0x18CB8020); }     /* pand (mask) */
    static uint64_t &ShiftCount() { return GAME_VAR(uint64_t, 0x18CB8028); }   /* psrld (count) */

    /* the clip bounds of the triangle's rows: 0x7FFF is set as the first (minY), 0xFFFF8001 as the second (GUESS) */
    static int32_t &MinY() { return GAME_VAR(int32_t, 0x18CA1544); }
    static int32_t &MaxY() { return GAME_VAR(int32_t, 0x18CA1548); }
};

/* hook entry of 0x18C2E8CB (cdecl, five stack arguments, the caller pops them) */
void CC_CDECL S4R_SoftwareTriangle_Draw(uint32_t vertex1, uint32_t vertex2, uint32_t vertex3, uint32_t texels, uint32_t shift);

} // namespace engine::gfxengine::landscape

#endif
