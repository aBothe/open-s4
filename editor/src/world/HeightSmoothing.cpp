/* HeightSmoothing.cpp - 0x41F9A0 (see HeightSmoothing.hpp). Transcribed from the listing: the byte pointers are written as
 * the original writes them (the highest keeps the larger height, the lowest the smaller, both as unsigned bytes). */
#include "world/HeightSmoothing.hpp"

#include "world/WorldBrushSupport.hpp"

namespace editor {
namespace world {

namespace {

/* the cell is counted when it carries a smoothing mark 1 or 2 */
bool IsCounted(int32_t cell) { return (SmoothingMarks()[cell] & 3) != 0; }

void RaiseHighest(uint8_t *highest, int32_t cell) {
    uint8_t height = Ground()[cell].height;
    if (height > *highest)
        *highest = height;
}

void LowerLowest(uint8_t *lowest, int32_t cell) {
    uint8_t height = Ground()[cell].height;
    if (height < *lowest)
        *lowest = height;
}

} // namespace

void CC_CDECL HeightSmoothing::NeighbourRangesOfMarked(int32_t cell, int32_t x, int32_t y, uint8_t *highestAbove,
                                                       uint8_t *lowestAbove, uint8_t *highestBelow,
                                                       uint8_t *lowestBelow) {
    int32_t width = MapWidth();
    uint8_t ownHeight = Ground()[cell].height;

    *highestAbove = 0;
    *lowestAbove = 0xE1;
    *highestBelow = 0;
    *lowestBelow = 0xE1;

    /* the row above: the cell above-left (when x - 1 is in the map), then the cell above */
    bool foundAbove = false;
    if (InMap(y - 1)) {
        if (InMap(x - 1) && IsCounted(cell - width - 1)) {
            foundAbove = true;
            RaiseHighest(highestAbove, cell - width - 1);
            LowerLowest(lowestAbove, cell - width - 1);
        }
        if (IsCounted(cell - width)) {
            RaiseHighest(highestAbove, cell - width);
            LowerLowest(lowestAbove, cell - width);
        } else if (!foundAbove) {
            *highestAbove = ownHeight;
            *lowestAbove = ownHeight;
        }
    } else {
        *highestAbove = ownHeight;
        *lowestAbove = ownHeight;
    }

    /* the row below: the cell below, then the cell below-right (when x + 1 is in the map) */
    if (!InMap(y + 1)) {
        *highestBelow = ownHeight;
        *lowestBelow = ownHeight;
        return;
    }
    bool foundBelow = false;
    if (IsCounted(cell + width)) {
        foundBelow = true;
        RaiseHighest(highestBelow, cell + width);
        LowerLowest(lowestBelow, cell + width);
    }
    if (InMap(x + 1) && IsCounted(cell + width + 1)) {
        RaiseHighest(highestBelow, cell + width + 1);
        LowerLowest(lowestBelow, cell + width + 1);
        return;
    }
    if (!foundBelow) {
        *highestBelow = ownHeight;
        *lowestBelow = ownHeight;
    }
}

} // namespace world
} // namespace editor
