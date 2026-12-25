/*
 * MiniMap.hpp - the minimap of GfxEngine.dll: its scale, the size of the view frame on it, the count of map cells per
 * minimap pixel and the drawing of the frame into the minimap area surface (the trace strings of 0x18C11720 name
 * "Clear mini map surface" and "LockMiniMapAreaSurface"). The minimap is 160 units wide: scale = 160 / map size.
 */
#ifndef S4R_ENGINE_GFXENGINE_MINIMAP_HPP
#define S4R_ENGINE_GFXENGINE_MINIMAP_HPP

#include "engine/gfxengine/GfxConstants.hpp"
#include "msvc6.h"

namespace engine::gfxengine {

struct GfxSurface;

class MiniMap {
public:
    /* the side of the count grid at 0x18C66AC8 (0x19A1 dwords = 162 * 162 bytes) */
    static constexpr int32_t kGridSide = 162;
    typedef uint8_t CellCounts[kGridSide][kGridSide]; /* [x][y] */
    static_assert(sizeof(CellCounts) == 0x19A1 * 4, "MiniMap::CellCounts");

    /* 0x18C11720 (cdecl, no arguments): clears the minimap area surface and draws the white frame of the view into it.
     * False without an initialized device or when a surface call fails. */
    static bool DrawViewFrame();
    /* 0x18C11990 (cdecl, no arguments): the scales from the map size */
    static void UpdateScale();
    /* 0x18C119D0 (cdecl, no arguments): the frame size from the output size, the triangle size and the scale */
    static void UpdateViewFrameSize();
    /* 0x18C11A40 (cdecl, no arguments): clears the grid and counts the map cells of every minimap pixel */
    static void CountCells();

    static float &PixelsPerCell() { return s_pixelsPerCell; }  /* 0x18C39F98: 160 / map size */
    static float &CellsPerPixel() { return s_cellsPerPixel; }  /* 0x18C39F9C: map size * 0.00625 */
    static float &Scale39FA0() { return s_scale39FA0; }        /* 0x18C39FA0: CellsPerPixel * 8; use not named */
    /* the float constants of UpdateScale (0x18C337B0 = 1/160, 0x18C337AC = 8, 0x18C337A8 = 160; named after their values) */
    static const float &OneOver160() { return constants::kOneOver160; }
    static const float &Eight() { return constants::kEight; }
    static const float &Width160() { return constants::kMiniMapWidth160; }
    static int32_t &ViewFrameWidth() { return s_viewFrameWidth; }   /* 0x18C39FA4 */
    static int32_t &ViewFrameHeight() { return s_viewFrameHeight; } /* 0x18C39FA8 */
    static CellCounts &Counts() { return s_counts; }                /* 0x18C66AC8 */

private:
    static float s_pixelsPerCell, s_cellsPerPixel, s_scale39FA0;
    static int32_t s_viewFrameWidth, s_viewFrameHeight;
    static CellCounts s_counts;

    /* the slots of the surface wrapper that GfxSurface::VTable does not name (thiscall on the wrapper) */
    typedef uint32_t(CC_THISCALL *LockFn)(GfxSurface *, uint32_t *pitchBytes, uint16_t **pixels, uint32_t arg3);
    typedef uint32_t(CC_THISCALL *UnlockFn)(GfxSurface *);
    static constexpr int kLockSlot = 0x1C / 4;
    static constexpr int kUnlockSlot = 0x20 / 4;

    /* fild; fmul; fistp under the current control word */
    static int32_t ScaleToPixels(int32_t value, float scale);
    /* fild; fmul; fadd; fistp */
    static int32_t ScaleToPixels(int32_t value, float scale, float bias);
};

} /* namespace engine::gfxengine */

#endif
