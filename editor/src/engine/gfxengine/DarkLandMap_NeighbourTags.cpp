/*
 * DarkLandMap_NeighbourTags.cpp - 0x18C02A90 (rebuilt): DarkLandMap::NeighbourTagsMatch, see DarkLandMap.hpp.
 *
 * The original reads the six neighbours one by one; a neighbour is read only when its x and y lie on the map (0 <= v < size),
 * else it is -1 and skipped. The checks run in this order and the first failing one returns false: (x-1,y-1), (x,y-1),
 * (x-1,y), (x+1,y), (x,y+1), (x+1,y+1). A neighbour passes when its tag equals the tag, or differs from it by at most one.
 */
#include "engine/EditorEngineSupport.hpp"
#include "engine/gfxengine/DarkLandMap.hpp"
#include "engine/gfxengine/TerrainCells.hpp"

namespace engine::gfxengine {

namespace {

/* the 3-bit tag of a cell: bits 3..5 of its flags3 byte */
inline int32_t TagOf(const GfxMapCell &cell)
{
    return (cell.flags3 >> 3) & 7;
}

} /* namespace */

bool DarkLandMap::NeighbourTagsMatch(int32_t x, int32_t y, int32_t index, int32_t tag)
{
    const int32_t size = TerrainCells::MapSize();
    const GfxMapCell *const cells = Cells();
    const auto inside = [size](int32_t v) { return v >= 0 && v < size; };

    /* -1 marks a neighbour that is not read (outside the map) */
    int32_t upLeft = -1, up = -1, left = -1, right = -1, down = -1, downRight = -1;
    if (inside(y - 1)) {
        if (inside(x - 1))
            upLeft = TagOf(cells[index - size - 1]);
        if (inside(x))
            up = TagOf(cells[index - size]);
    }
    if (inside(y)) {
        if (inside(x - 1))
            left = TagOf(cells[index - 1]);
        if (inside(x + 1))
            right = TagOf(cells[index + 1]);
    }
    if (inside(y + 1)) {
        if (inside(x))
            down = TagOf(cells[index + size]);
        if (inside(x + 1))
            downRight = TagOf(cells[index + size + 1]);
    }

    const int32_t neighbours[6] = {upLeft, up, left, right, down, downRight};
    for (const int32_t value : neighbours) {
        if (value == -1 || value == tag)
            continue;
        const int32_t difference = tag - value;
        if (difference > 1 || difference < -1)
            return false;
    }
    return true;
}

bool CC_CDECL S4R_DarkLandMap_NeighbourTagsMatch(int32_t x, int32_t y, int32_t index, int32_t tag)
{
    return DarkLandMap::NeighbourTagsMatch(x, y, index, tag);
}

} /* namespace engine::gfxengine */
