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

    /* the variables of the DLL that the routine works in (0x18CA1200..0x18CB7DA0 and 0x18CB8000..0x18CB8078), all zero at
     * start. The names of the fields are GUESSES from their uses */

    /* one side of the triangle, per screen row (0x18CA159C left, 0x18CAC99C right): x, and on the left side the start
     * values of the texture position and of the six colour channels */
    static constexpr int32_t kRows = 4320; /* 1280 in the original; raised for configured screen heights */
    struct EdgeTable {
        uint32_t x[kRows];
        uint32_t u[kRows];          /* +0x1400: attribute +0x18, 16.16 */
        uint32_t v[kRows];          /* +0x2800: attribute +0x1C, 16.16 */
        uint32_t colour12[kRows];   /* +0x3C00: the channel of vertex byte +0x12 */
        uint32_t colour11[kRows];   /* +0x5000 */
        uint32_t colour10[kRows];   /* +0x6400 */
        uint32_t colour16[kRows];   /* +0x7800 */
        uint32_t colour15[kRows];   /* +0x8C00 */
        uint32_t colour14[kRows];   /* +0xA000 */
    };
    static_assert(sizeof(EdgeTable) == 9 * 4 * kRows, "one side of the edge tables");
    static inline EdgeTable s_edges[2] = {};     /* [0] left, [1] right */

    static inline uint32_t s_poolCursor = 0;     /* 0x18CA1200: address of the next free vertex of the pool */
    static inline uint32_t s_pool[12][8] = {};   /* 0x18CA1204: the vertices the clipper creates, 0x20 bytes each */
    static inline uint32_t s_clipList[96] = {};  /* 0x18CA1384: vertex addresses, the outputs of the two clip passes */

    static inline uint32_t s_texelBase = 0;      /* 0x18CA1538: the texels argument of the call */
    static inline uint32_t s_rowBase = 0;        /* 0x18CA153C: address of the first x of the current edge */
    static inline int32_t s_minY = 0;            /* 0x18CA1544: the rows of the triangle */
    static inline int32_t s_maxY = 0;            /* 0x18CA1548 */
    static inline uint32_t s_attrA = 0;          /* 0x18CA1590: the x step of attribute +0x18, rotated by 16 */
    static inline uint32_t s_attrB = 0;          /* 0x18CA1594: the same for attribute +0x1C */

    static inline uint16_t s_savedControlWord = 0;    /* 0x18CB7D9C: the caller's x87 control word */
    static inline uint16_t s_triangleControlWord = 0; /* 0x18CB7D9E: the control word of the routine */

    /* 0x18CB8000: the x steps of the colour channels, index = vertex byte - 0x10 (index 3 and 7 are not written); the
     * texel loop loads the two halves as qwords */
    alignas(8) static inline int16_t s_gradient[8] = {};
    static uint64_t GradientQword(uint32_t half)
    {
        uint64_t q;
        __builtin_memcpy(&q, &s_gradient[half * 4u], sizeof q);
        return q;
    }

    /* 0x18CB8010..0x18CB8028: the masks of the pixel conversion, written by SetColourConstants */
    static inline uint64_t s_maskLow = 0;      /* pand (mask) */
    static inline uint64_t s_multiplier = 0;   /* pmaddwd (multiplier) */
    static inline uint64_t s_maskHigh = 0;     /* pand (mask) */
    static inline uint64_t s_shiftCount = 0;   /* psrld (count) */

    /* 0x18CB8070 and 0x18CB8074: the texel steps of the row loop. [1] is slope18 + (slope1C << shift), [0] is that plus
     * 1 << shift; the loop takes [0] when the v fraction carries */
    static inline uint32_t s_texelStep[2] = {};

    /* the source qwords of the two colour formats that SetColourConstants copies into MaskLow..ShiftCount (0x18CB8030..68) */
    static constexpr uint64_t Format555Low() { return 0x00F800F800F800F8ull; } /* 0x18CB8030 */
    static constexpr uint64_t Format555Multiplier() { return 0x2000000820000008ull; } /* 0x18CB8038 */
    static constexpr uint64_t Format555High() { return 0x0000F8000000F800ull; } /* 0x18CB8040 */
    static constexpr uint64_t Format555Shift() { return 0x0000000000000006ull; } /* 0x18CB8048 */
    static constexpr uint64_t Format565Low() { return 0x00F800F800F800F8ull; } /* 0x18CB8050 */
    static constexpr uint64_t Format565Multiplier() { return 0x2000000420000004ull; } /* 0x18CB8058 */
    static constexpr uint64_t Format565High() { return 0x0000FC000000FC00ull; } /* 0x18CB8060 */
    static constexpr uint64_t Format565Shift() { return 0x0000000000000005ull; } /* 0x18CB8068 */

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
    static inline uint32_t s_texelShift = 8;   /* 0x18C3A73C */

};

/* hook entry of 0x18C2E8CB (cdecl, five stack arguments, the caller pops them) */
void CC_CDECL S4R_SoftwareTriangle_Draw(uint32_t vertex1, uint32_t vertex2, uint32_t vertex3, uint32_t texels, uint32_t shift);

} // namespace engine::gfxengine::landscape

#endif
