/*
 * MapViewGeometry.cpp - 0x18C068D0 (rebuilt): the cell scale of the map view.
 */
#include "s4.h"
#include "engine/gfxengine/MapViewGeometry.hpp"

namespace engine::gfxengine {

uint32_t MapViewGeometry::UpdateCellScreenScale()
{
    /* fld [0x18C333F0] (1.65); fmul [0x18C31138]; fistp qword: the product is not rounded to a float first, so the
     * x87 product is taken as the original takes it */
    int64_t scaled;
    __asm__ volatile("flds %[a]\n\t"
                     "fmuls %[b]\n\t"
                     "fistpll %[r]"
                     : [r] "=m"(scaled)
                     : [a] "m"(MapViewGeometry::ScreenScaleFactor()), [b] "m"(GAME_VAR(float, 0x18C31138))
                     : "st");
    const uint32_t low = uint32_t(scaled);
    CellScreenScale() = int32_t(low);
    return low;
}

uint32_t CC_CDECL S4R_MapViewGeometry_UpdateCellScreenScale()
{
    return MapViewGeometry::UpdateCellScreenScale();
}

} // namespace engine::gfxengine
