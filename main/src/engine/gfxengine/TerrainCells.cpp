/*
 * TerrainCells.cpp - 0x18C02070, 0x18C02590 (and the helper 0x18C02240) of GfxEngine.dll.
 */
#include "s4.h"
#include "engine/gfxengine/TerrainCells.hpp"

namespace engine::gfxengine {

bool TerrainCells::MayBorder(int32_t type, int32_t neighbourType)
{
    if (type == neighbourType || neighbourType == -1)
        return true;
    for (const int16_t *entry = AllowedNeighbours(type); *entry != -1; ++entry) {
        if (*entry == neighbourType)
            return true;
    }
    return false;
}

bool CC_CDECL S4R_TerrainCells_MayBorder(int32_t type, int32_t neighbourType)
{
    return TerrainCells::MayBorder(type, neighbourType);
}

int32_t TerrainCells::MarkNeighbour(int32_t index)
{
    Cell &cell = Cells()[index];
    const int32_t type = cell.groundType;
    cell.flags |= kRedraw;
    return type;
}

bool TerrainCells::CanChangeGroundType(int32_t x, int32_t y, int32_t index, int32_t newType)
{
    const int32_t size = MapSize();
    int32_t upLeft = -1, up = -1, left = -1, right = -1, down = -1, downRight = -1;

    if (y - 1 >= 0 && y - 1 < size) {
        if (x - 1 >= 0 && x - 1 < size)
            upLeft = MarkNeighbour(index - size - 1);
        if (x >= 0 && x < size)
            up = MarkNeighbour(index - size);
    }
    if (y + 1 >= 0 && y + 1 < size) {
        if (x >= 0 && x < size)
            down = MarkNeighbour(index + size);
        if (x + 1 >= 0 && x + 1 < size)
            downRight = MarkNeighbour(index + size + 1);
    }
    if (y >= 0 && y < size) {
        if (x - 1 >= 0 && x - 1 < size)
            left = MarkNeighbour(index - 1);
        if (x + 1 >= 0 && x + 1 < size)
            right = MarkNeighbour(index + 1);
    }

    return MayBorder(newType, upLeft) && MayBorder(newType, up) && MayBorder(newType, left)
        && MayBorder(newType, right) && MayBorder(newType, down) && MayBorder(newType, downRight);
}

void TerrainCells::UpdateShading(int32_t index, bool isNeighbour)
{
    /* the original recurses for the upper cell and loops (with isNeighbour set) for the lower one */
    for (;;) {
        const int32_t size = MapSize();
        const int32_t count = CellCount();
        Cell &cell = Cells()[index];
        const int32_t own = cell.height;
        const int32_t above = index >= size ? Cells()[index - size].height : own;
        const int32_t below = index < count - size ? Cells()[index + size].height : own;
        const int32_t slope = above - below;
        const int32_t shade = slope == 0 ? 8 : (slope >> 1) + 8; /* sar: rounds down */
        cell.shade = static_cast<uint8_t>((cell.shade & 0xF0) | (shade & 0x0F));
        cell.flags |= kRedraw;
        if (isNeighbour)
            return;
        if (index >= MapSize())
            UpdateShading(index - MapSize(), true);
        if (index >= CellCount() - MapSize())
            return;
        isNeighbour = true;
        index += MapSize();
    }
}

} /* namespace engine::gfxengine */
