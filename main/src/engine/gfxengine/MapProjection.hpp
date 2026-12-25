/*
 * MapProjection.hpp - the conversion between map cells and screen positions of GfxEngine.dll (image base 0x18C00000).
 */
#ifndef S4R_ENGINE_GFXENGINE_MAPPROJECTION_HPP
#define S4R_ENGINE_GFXENGINE_MAPPROJECTION_HPP

#include "engine/gfxengine/GfxImports.hpp"
#include "engine/gfxengine/GfxConstants.hpp"
#include "s4.h"

namespace engine::gfxengine {

/* hook entry of 0x18C068F0 (cdecl, four arguments, the caller cleans): (bx - ax)^2 + (by - ay)^2 */
int32_t CC_CDECL S4R_MapProjection_SquaredDistance(int32_t ax, int32_t ay, int32_t bx, int32_t by);

class MapProjection {
public:
    /* 0x18C06760, cdecl: the screen position of the cell (x, y). Both outputs are 0 without a cell array. */
    static void CC_CDECL ScreenOffsetOfCell(int32_t x, int32_t y, int32_t *offX, int32_t *offY);
    /* 0x18C05EC0, cdecl: the map cell closest to the screen position (x, y). Returns the cell index, or -1 (no cell
     * array, or the first guess is outside the map, or the search left the map). With the low byte of outsideMap set, a
     * first guess outside the map is left in mapX and mapY. */
    static int32_t CC_CDECL ClosestMapPoint(int32_t x, int32_t y, int32_t *mapX, int32_t *mapY, int32_t outsideMap);

    /* the two above under the names the callers of their original entry addresses use */
    static void ScreenOffsetOfCellAtEntry(int32_t x, int32_t y, int32_t *offX, int32_t *offY)
    {
        ScreenOffsetOfCell(x, y, offX, offY);
    }
    static int32_t ClosestMapPointAtEntry(int32_t x, int32_t y, int32_t *mapX, int32_t *mapY, int32_t outsideMap)
    {
        return ClosestMapPoint(x, y, mapX, mapY, outsideMap);
    }

    /* the result of GetScreenOffsetsByMapIndices for a screen position: 1 when a value is negative or past the render
     * size, 3 when both are inside it */
    static int32_t ScreenOffsetStatus(int32_t x, int32_t y);
    /* the height byte of the map cell (x, y) of the game's cell array; the caller has checked the bounds */
    static uint8_t CellHeight(int32_t x, int32_t y);

    /* 0x18C064B0, cdecl: the screen position of the cell and its extent above and below it. Without a cell array only
     * offX and offY are written (both 0). */
    static void CC_CDECL CellExtent(int32_t x, int32_t y, int32_t *offX, int32_t *offY, int32_t *above, int32_t *below);

private:
    /* MSVCRT _controlfp through GfxEngine's import slot */
    static uint32_t ControlFp(uint32_t value, uint32_t mask)
    {
        return engine::gfxengine::GfxImports::controlfp(value, mask);
    }
    /* 0x18C068F0, cdecl: (bx - ax)^2 + (by - ay)^2 (the rebuilt entry, S4R_MapProjection_SquaredDistance) */
    static int32_t SquaredDistance(int32_t ax, int32_t ay, int32_t bx, int32_t by)
    {
        return S4R_MapProjection_SquaredDistance(ax, ay, bx, by);
    }

    /* 0x18C33460: the constant -1/32 that CellExtent's lift multiplies with (the name is a GUESS from its use) */
    static const float &NegativeThirtySecond() { return constants::kNegativeThirtySecond; }

    static constexpr uint32_t kRoundingMask = 0x300; /* _MCW_RC */
    static constexpr uint32_t kRoundChop = 0x300;    /* _RC_CHOP */
    static constexpr int32_t kNoDistance = 30000;
};

} /* namespace engine::gfxengine */

#endif
