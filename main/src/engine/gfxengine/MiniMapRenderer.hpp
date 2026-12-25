/*
 * MiniMapRenderer.hpp - the minimap drawing of GfxEngine.dll into the surface wrapper at GfxDevice +0x108: the full redraw
 * and the per-frame incremental passes that RenderFrame calls. All are cdecl without arguments and return a bool in al.
 *
 * The scales and the grid of cell counts per pixel (the reload values of the countdown) are MiniMap's (MiniMap.hpp).
 *
 * The minimap has 160 rows of 160 pixels; row y starts y/2 pixels further left (the slanted map), from x = 80 in the
 * surface. The incremental passes handle one pixel (terrain) or map cell (objects) of every 8x8 block per frame.
 */
#ifndef S4R_ENGINE_GFXENGINE_MINIMAPRENDERER_HPP
#define S4R_ENGINE_GFXENGINE_MINIMAPRENDERER_HPP

#include "engine/gfxengine/GfxVariables.hpp"
#include "engine/gfxengine/GfxConstants.hpp"
#include "msvc6.h"
#include "engine/IGfxEngine.hpp"
#include "engine/gfxengine/MiniMap.hpp"
#include <stddef.h>

namespace engine::gfxengine {

class MiniMapRenderer {
public:
    static bool CC_CDECL Redraw();             /* 0x18C10EC0: the whole terrain, then all objects */
    static bool CC_CDECL RefreshObjectsStep(); /* 0x18C10C90 */
    static bool CC_CDECL RefreshTerrainStep(); /* 0x18C10920 */
    static void CC_CDECL AdvanceScanPhase();   /* 0x18C11B10 */
    static void CC_CDECL CopyOwnerColours();   /* 0x18C11B90 (cdecl, ret 0): entries 1.. of OwnerColours from 0x18C337C0 */

    static constexpr int kSize = 0xA0;       /* rows and pixels per row */
    /* the per-pixel grids are 162 x 162, indexed [x * 162 + y] */
    static constexpr int kGridStride = MiniMap::kGridSide;

    struct Colour {
        int32_t red, green, blue;
    };
    struct TerrainColour {
        uint8_t red, green, blue;
    };

private:
    /* 0x18C737D4 / 0x18C737D8: the pixel of the 8x8 block that the incremental passes handle this frame */
    static int32_t &ScanX() { return s_scanX; }
    static int32_t &ScanY() { return s_scanY; }
    /* the float colour factors of the minimap: -31/255 (red, and green on 555) and -63/255 (green on 565) */
    static const float &NegativeThirtyOneOver255() { return constants::kNegativeThirtyOneOver255; }
    static const float &NegativeSixtyThreeOver255() { return constants::kNegativeSixtyThreeOver255; }
    /* 0x18C6D150: per pixel, the frames until the object pass or the terrain pass may draw it again (0 = now; an object
     * with a minimap colour of its own, set by Redraw to 0xFF) */
    static uint8_t *Countdown() { return s_countdown; }
    /* 0x18C667C8: the minimap colour of each landscape type (cell byte 1) */
    static const TerrainColour *TerrainColours() { return reinterpret_cast<const TerrainColour *>((GFX_ADDR(S4R_terrainColours) + 0x200)); }
    /* 0x18C739E0, indexed by the owner id (entries 1.. are copied from 0x18C337C0 by 0x18C11B90) */
    static const Colour *OwnerColours() { return reinterpret_cast<const Colour *>((GFX_ADDR(S4R_playerColours) + 0x200)); }
    /* the game's callbacks are EngineCallbacks::MiniMapColor() and EngineCallbacks::OwnerId() */

    static uint16_t TerrainPixel(const uint8_t *cell);

    static int32_t s_scanX, s_scanY;
    static uint8_t s_countdown[kGridStride * kGridStride];
};

static_assert(sizeof(MiniMapRenderer::Colour) == 12, "owner colour entry");
static_assert(sizeof(MiniMapRenderer::TerrainColour) == 3, "terrain colour entry");

/* hook entry of 0x18C11B90 (cdecl, no arguments, ret 0) */
void CC_CDECL S4R_MiniMapRenderer_CopyOwnerColours();

} /* namespace engine::gfxengine */

#endif
