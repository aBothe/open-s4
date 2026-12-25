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

    /* the source qwords of the two colour formats that SetColourConstants copies into MaskLow..ShiftCount (0x18CB8030..68) */
    static constexpr uint64_t Format555Low() { return 0x00F800F800F800F8ull; } /* 0x18CB8030 */
    static constexpr uint64_t Format555Multiplier() { return 0x2000000820000008ull; } /* 0x18CB8038 */
    static constexpr uint64_t Format555High() { return 0x0000F8000000F800ull; } /* 0x18CB8040 */
    static constexpr uint64_t Format555Shift() { return 0x0000000000000006ull; } /* 0x18CB8048 */
    static constexpr uint64_t Format565Low() { return 0x00F800F800F800F8ull; } /* 0x18CB8050 */
    static constexpr uint64_t Format565Multiplier() { return 0x2000000420000004ull; } /* 0x18CB8058 */
    static constexpr uint64_t Format565High() { return 0x0000FC000000FC00ull; } /* 0x18CB8060 */
    static constexpr uint64_t Format565Shift() { return 0x0000000000000005ull; } /* 0x18CB8068 */

    /* the gradient table at 0x18CB8000: one int16 per channel, index = channel - 0x10 (channels 0x10..0x12 at index 0..2,
     * channels 0x14..0x16 at index 4..6; index 3 is not written). Written by the gradient step of Draw (GUESS on the layout) */
    static int16_t &GradientWord(uint32_t index) { return GAME_VAR(int16_t, 0x18CB8000u + index * 2u); }
    /* the two qwords of the table, loaded into the mm6 and mm7 of the texel loop */
    static uint64_t &GradientQwordLow() { return GAME_VAR(uint64_t, 0x18CB8000); }
    static uint64_t &GradientQwordHigh() { return GAME_VAR(uint64_t, 0x18CB8008); }

    /* the texel steps of the row loop: TexelStep (0x18CB8074) is slope18 + (slope1C << shift), TexelStepPlusOne (0x18CB8070)
     * is that plus 1 << shift (GUESS on the names). TexelStepAt is the same table indexed by a byte offset */
    static uint32_t &TexelStep() { return GAME_VAR(uint32_t, 0x18CB8074); }
    static uint32_t &TexelStepPlusOne() { return GAME_VAR(uint32_t, 0x18CB8070); }
    static uint32_t &TexelStepAt(uint32_t offset) { return GAME_VAR(uint32_t, 0x18CB8074u + offset); }

    /* the texel base pointer of the call (the texels argument, stored at entry) and the base of the current row (GUESS) */
    static uint32_t &TexelBase() { return GAME_VAR(uint32_t, 0x18CA1538); }
    static uint32_t &RowBase() { return GAME_VAR(uint32_t, 0x18CA153C); }

    /* the float constants of the clip, gradient and slope code (0x18C3A700..0x18C3A728; the names are GUESSES) */
    static constexpr float kClipLowerBound = 0.0f;           /* 0x18C3A700 */
    static constexpr float kColourScale = 8388608.0f;        /* 0x18C3A704: 2^23 */
    static constexpr float kHalfColourScale = 4194304.0f;    /* 0x18C3A708: 2^22 */
    static constexpr float kFixedScale = 262144.0f;          /* 0x18C3A710 */
    static constexpr float kGradientNumerator = 128.0f;      /* 0x18C3A718 */
    static constexpr float kHalfConstant = 0.5f;             /* 0x18C3A71C */
    static constexpr float kPixelCentre = 0.5f;              /* 0x18C3A720 */
    static constexpr float kInverseNumerator = 1.0f;         /* 0x18C3A728 */
    static const float &GradientNumerator() { return kGradientNumerator; }  /* 128: divided by the determinant */
    static const float &HalfConstant() { return kHalfConstant; }       /* 0.5 */
    static const float &FixedScale() { return kFixedScale; }         /* 2^18 */
    static const float &InverseNumerator() { return kInverseNumerator; }   /* divided by the row's height */
    static const float &PixelCentre() { return kPixelCentre; }        /* added to the row's y */
    /* the shift count of the texel steps (cl is taken & 31 by the shift) */
    static uint32_t &TexelShift() { return GAME_VAR(uint32_t, 0x18C3A73C); }

    /* the clip bounds of the triangle's rows: 0x7FFF is set as the first (minY), 0xFFFF8001 as the second (GUESS) */
    static int32_t &MinY() { return GAME_VAR(int32_t, 0x18CA1544); }
    static int32_t &MaxY() { return GAME_VAR(int32_t, 0x18CA1548); }
};

/* hook entry of 0x18C2E8CB (cdecl, five stack arguments, the caller pops them) */
void CC_CDECL S4R_SoftwareTriangle_Draw(uint32_t vertex1, uint32_t vertex2, uint32_t vertex3, uint32_t texels, uint32_t shift);

} // namespace engine::gfxengine::landscape

#endif
