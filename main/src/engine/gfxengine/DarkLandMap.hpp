/*
 * DarkLandMap.hpp - the dark land bits of GfxEngine.dll's map table (the export SetDarkLand).
 */
#ifndef S4R_ENGINE_GFXENGINE_DARKLANDMAP_HPP
#define S4R_ENGINE_GFXENGINE_DARKLANDMAP_HPP

#include "s4.h"
#include "engine/gfxengine/GfxMapCell.hpp"

namespace engine::gfxengine {

class DarkLandMap {
public:
    /* 0x18C02280, cdecl: sets or clears the dark land bit of the cell (x, y) and updates it and its neighbours.
     * The low byte of flag counts. minRow and maxRow receive the row range that changed. */
    static void CC_CDECL SetCell(int32_t x, int32_t y, uint32_t flag, int32_t *minRow, int32_t *maxRow);
    /* SetCell through its original entry address (hooked to the above) */
    static void SetCellAtEntry(int32_t x, int32_t y, uint32_t flag, int32_t *minRow, int32_t *maxRow)
    {
        ((void(CC_CDECL *)(int32_t, int32_t, uint32_t, int32_t *, int32_t *))0x18C02280)(x, y, flag, minRow, maxRow);
    }

    /* 0x18C02310, cdecl: updates the cell (index, x, y) and its neighbours; recurses into the four neighbours and the
     * one diagonal while noRecurse is 0, then loops for the cell above (y - 1) with noRecurse set */
    static void CC_CDECL UpdateCell(int32_t index, int32_t x, int32_t y, int32_t noRecurse);

private:
    /* the table's size and cell array, stored by 0x18C02050 */
    static int32_t &Size() { return GAME_VAR(int32_t, 0x18C3B6B4); }
    static GfxMapCell *Cells() { return GAME_VAR(GfxMapCell *, 0x18C3B6BC); }
    /* the changed row range, widened by 0x18C02310 */
    static int32_t &MinRow() { return GAME_VAR(int32_t, 0x18C3B37C); }
    static int32_t &MaxRow() { return GAME_VAR(int32_t, 0x18C3B6B8); }
};

/* hook entry of DarkLandMap::UpdateCell (0x18C02310, cdecl; the original's eax is not read by any caller) */
void CC_CDECL S4R_DarkLandMap_UpdateCell(int32_t index, int32_t x, int32_t y, int32_t noRecurse);

} /* namespace engine::gfxengine */

#endif
