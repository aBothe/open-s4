/*
 * CornerSample.hpp - what the landscape draw reads for one corner of a triangle: from the map cell (4 bytes) and the
 * shade level of the column. The original has this inline four times (from 0x18C2399E, 0x18C23AE7, 0x18C23CA9 and
 * 0x18C23DEF); each block stores the results in its own stack slots.
 */
#ifndef S4R_ENGINE_GFXENGINE_LANDSCAPE_CORNERSAMPLE_HPP
#define S4R_ENGINE_GFXENGINE_LANDSCAPE_CORNERSAMPLE_HPP

#include "msvc6.h"
#include "game/map/CellKind.hpp"
#include "engine/gfxengine/landscape/BodyMath.hpp"
#include "engine/gfxengine/landscape/Globals.hpp"
#include "engine/gfxengine/CellFlagTable.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/MapViewGeometry.hpp"

namespace engine::gfxengine::landscape {

struct CornerSample {
    int32_t lift;         /* the screen y offset of the corner, from the height (cell byte 0) */
    uint32_t diffuse;     /* the vertex colours of the shade level and the light (low nibble of cell byte 2) */
    uint32_t specular;
    game::map::CellKind drawnKind; /* the cell's kind as it is drawn: the textures are looked up by it */
    uint8_t flagged;      /* bit 6 of cell byte 2 */

    /* the screen y offset in 16.16 of a height: fild; fmul 24 << 16; fmul 1.65; fmul 1/32; fistp. The original runs this
     * under the control word 0x0C7F, so every product is cut to single precision and the result is truncated */
    static int32_t Lift(uint8_t height)
    {
        double v = ChopToFloat(static_cast<double>(height) * static_cast<double>(MapViewGeometry::ViewWidthFloat()));
        v = ChopToFloat(v * static_cast<double>(ColumnFactor()));
        v = ChopToFloat(v * static_cast<double>(ThirtySecondScale()));
        return static_cast<int32_t>(v);
    }

    /* cell: the address of the map cell record; level: the shade level of the column (0..15) */
    static CornerSample At(int32_t cell, int32_t level)
    {
        CornerSample c;

        c.lift = Lift(TileByte(cell, 0));

        /* byte 2: the low nibble counts only when bit 7 is clear; byte 3: two 3-bit variations */
        const uint32_t light = TileByte(cell, 2);
        const uint32_t variation = TileByte(cell, 3);
        const uint32_t variationA = variation & 7u;
        const uint32_t variationB = (variation >> 3) & 7u;
        const uint32_t row = (static_cast<uint32_t>(level) << 4) + (((light >> 7) - 1u) & light & 0xFu);
        const uint32_t colour = (row * 8u + variationA) * 8u + variationB;
        c.diffuse = ColourDiffuse(colour * 8u);
        c.specular = ColourSpecular(colour * 8u);
        c.flagged = (light & 0x40u) != 0 ? 1 : 0;

        /* the table gives the kind it is drawn as: Shore as Beach, the others as themselves */
        c.drawnKind = static_cast<game::map::CellKind>(DrawnKindByte(static_cast<uint32_t>(TileByte(cell, 1))));
        /* Dirt and DirtStony are drawn as Grass where the table by level and variation says so */
        if (c.drawnKind == game::map::CellKind::Dirt || c.drawnKind == game::map::CellKind::DirtStony) {
            const uint32_t index = (variationA + (static_cast<uint32_t>(level) << 7)) * 8u + variationB;
            if ((CellFlagTable::EntryWord(index * 8u) & 0xFFu) <= 0x3Bu)
                c.drawnKind = game::map::CellKind::Grass;
        }
        return c;
    }

    /* a corner outside the map */
    static CornerSample Outside()
    {
        return {0, SampleAUnsigned(), SampleBUnsigned(), game::map::CellKind::Water7, 0};
    }
};

} // namespace engine::gfxengine::landscape

#endif
