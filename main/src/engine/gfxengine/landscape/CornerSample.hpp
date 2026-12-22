/*
 * CornerSample.hpp - what the landscape draw reads for one corner of a triangle: from the map cell (4 bytes) and the
 * shade level of the column. The original has this inline four times (from 0x18C2399E, 0x18C23AE7, 0x18C23CA9 and
 * 0x18C23DEF); each block stores the results in its own stack slots.
 */
#ifndef S4R_ENGINE_GFXENGINE_LANDSCAPE_CORNERSAMPLE_HPP
#define S4R_ENGINE_GFXENGINE_LANDSCAPE_CORNERSAMPLE_HPP

#include "msvc6.h"
#include "engine/gfxengine/landscape/BodyMath.hpp"

namespace engine::gfxengine::landscape {

struct CornerSample {
    int32_t lift;         /* the screen y offset of the corner, from the height (cell byte 0) */
    uint32_t diffuse;     /* the vertex colours of the shade level and the light (low nibble of cell byte 2) */
    uint32_t specular;
    int32_t textureClass; /* the ground type (cell byte 1) as the texture tables index it */
    uint8_t flagged;      /* bit 6 of cell byte 2 */

    /* cell: the address of the map cell record; level: the shade level of the column (0..15) */
    template <typename Real>
    static CornerSample At(int32_t cell, int32_t level)
    {
        CornerSample c;

        /* x87 in the original, stored with fistp. Real is the precision each rebuilt block has used so far: float
         * for the first and fourth corner, double for the second and third; the results can differ */
        Real height = static_cast<Real>(TileByte(cell, 0));
        height = height * static_cast<Real>(GAME_VAR(float, 0x18C3A508));
        height = height * static_cast<Real>(GAME_VAR(float, 0x18C33974));
        height = height * static_cast<Real>(GAME_VAR(float, 0x18C3345C));
        c.lift = static_cast<int32_t>(RoundHalfEven(height));

        /* byte 2: the low nibble counts only when bit 7 is clear; byte 3: two 3-bit variations */
        const uint32_t light = TileByte(cell, 2);
        const uint32_t variation = TileByte(cell, 3);
        const uint32_t variationA = variation & 7u;
        const uint32_t variationB = (variation >> 3) & 7u;
        const uint32_t row = (static_cast<uint32_t>(level) << 4) + (((light >> 7) - 1u) & light & 0xFu);
        const uint32_t colour = (row * 8u + variationA) * 8u + variationB;
        c.diffuse = GAME_VAR(uint32_t, 0x18C783DC + colour * 8u);
        c.specular = GAME_VAR(uint32_t, 0x18C783E0 + colour * 8u);
        c.flagged = (light & 0x40u) != 0 ? 1 : 0;

        c.textureClass = GAME_VAR(uint8_t, 0x18C33A8C + static_cast<uint32_t>(TileByte(cell, 1)));
        /* classes 0x1C and 0x1D become 0x10 where the table by level and variation says so */
        if (c.textureClass == 0x1C || c.textureClass == 0x1D) {
            const uint32_t index = (variationA + (static_cast<uint32_t>(level) << 7)) * 8u + variationB;
            if ((GAME_VAR(uint32_t, 0x18C793DC + index * 8u) & 0xFFu) <= 0x3Bu)
                c.textureClass = 0x10;
        }
        return c;
    }

    /* a corner outside the map */
    static CornerSample Outside()
    {
        return {0, GAME_VAR(uint32_t, 0x18C76B9C), GAME_VAR(uint32_t, 0x18C76BDC), 7, 0};
    }
};

} // namespace engine::gfxengine::landscape

#endif
