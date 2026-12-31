/*
 * DarkLandMap.cpp - see DarkLandMap.hpp.
 */
#include "engine/gfxengine/DarkLandMap.hpp"
#include "engine/gfxengine/TerrainCells.hpp"

namespace engine::gfxengine {

/* 0x18C02280 (cdecl, ret 0). The original has no bounds check here (0x18C02310 has one). */
void CC_CDECL DarkLandMap::SetCell(int32_t x, int32_t y, uint32_t flag, int32_t *minRow, int32_t *maxRow)
{
    const int32_t index = static_cast<int32_t>(static_cast<uint32_t>(TerrainCells::MapSize()) * static_cast<uint32_t>(y)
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

/* 0x18C02310 (cdecl, ret 0). Bit 0x80 of flags2 is set on a cell that is not dark and has 1 to 6 dark cells in its
 * neighbourhood (the name is a guess; its use is not known). */
void CC_CDECL DarkLandMap::UpdateCell(int32_t index, int32_t x, int32_t y, int32_t noRecurse)
{
    const uint8_t kCountFlag = 0x80;
    /* the original loops (with noRecurse set from now on) for the cell above, (x, y - 1) */
    for (;;) {
        const int32_t size = TerrainCells::MapSize();
        if (x < 0 || x >= size || y < 0 || y >= size)
            return;
        if (y < MinRow())
            MinRow() = y;
        if (y > MaxRow())
            MaxRow() = y;

        GfxMapCell *cells = Cells();
        int32_t count = (cells[index].flags2 & GfxMapCell::kDarkLand) != 0 ? 1 : 0;
        /* a neighbour: counts when it is dark, and gets the redraw bit */
        auto touch = [&](int32_t n) {
            if ((cells[n].flags2 & GfxMapCell::kDarkLand) != 0)
                ++count;
            cells[n].flags3 |= GfxMapCell::kRedraw;
        };

        const bool upOk = y - 1 >= 0 && y - 1 < size;
        const bool downOk = y + 1 >= 0 && y + 1 < size;
        const bool leftOk = x - 1 >= 0 && x - 1 < size;
        const bool rightOk = x + 1 >= 0 && x + 1 < size;
        if (upOk) {
            if (leftOk)
                touch(index - size - 1);
            touch(index - size);
        }
        if (rightOk)
            touch(index + 1);
        if (downOk) {
            if (rightOk)
                touch(index + size + 1);
            touch(index + size);
        }
        if (leftOk)
            touch(index - 1);

        uint8_t &flags2 = cells[index].flags2;
        if (count == 0 || count == 7 || (flags2 & GfxMapCell::kDarkLand) != 0)
            flags2 &= static_cast<uint8_t>(~kCountFlag);
        else
            flags2 |= kCountFlag;

        if ((noRecurse & 0xFF) != 0)
            return;
        UpdateCell(index + 1, x + 1, y, 1);
        UpdateCell(index - 1, x - 1, y, 1);
        UpdateCell(index + size + 1, x + 1, y + 1, 1);
        UpdateCell(index + size, x, y + 1, 1);
        UpdateCell(index - size - 1, x - 1, y - 1, 1);

        index -= size;
        y -= 1;
        noRecurse = 1;
    }
}

void CC_CDECL S4R_DarkLandMap_UpdateCell(int32_t index, int32_t x, int32_t y, int32_t noRecurse)
{
    DarkLandMap::UpdateCell(index, x, y, noRecurse);
}

} /* namespace engine::gfxengine */
