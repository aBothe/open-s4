/*
 * DarkLandMap.cpp - see DarkLandMap.hpp.
 */
#include "engine/gfxengine/DarkLandMap.hpp"

namespace engine::gfxengine {

/* 0x18C02280 (cdecl, ret 0). The original has no bounds check here (0x18C02310 has one). */
void CC_CDECL DarkLandMap::SetCell(int32_t x, int32_t y, uint32_t flag, int32_t *minRow, int32_t *maxRow)
{
    const int32_t index = static_cast<int32_t>(static_cast<uint32_t>(Size()) * static_cast<uint32_t>(y)
                                               + static_cast<uint32_t>(x));
    GfxMapCell *cells = Cells();
    if (static_cast<uint8_t>(flag) != 0 && cells[index].byte1 > 7)
        cells[index].flags2 |= GfxMapCell::kDarkLand;
    else
        cells[index].flags2 &= static_cast<uint8_t>(~GfxMapCell::kDarkLand);
    Cells()[index].flags3 |= GfxMapCell::kRedraw;
    MaxRow() = y;
    MinRow() = y;
    UpdateCell(index, x, y, 0);
    *minRow = MinRow();
    *maxRow = MaxRow();
}

} /* namespace engine::gfxengine */
