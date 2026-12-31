/* LandscapeHeightSmoothing.cpp - 0x41F200 (see LandscapeHeightSmoothing.hpp). Transcribed from the listing
 * build\editor\listing\0041f200.asm. The jumps of the original are the early returns of SmoothCell and the loops of Smooth.
 * Stack slots of the listing (P = esp after the prologue): offX P+0x18, offY P+0x10, ring P+0x28, ringCells P+0x44, the
 * pass index P+0x40, changed P+0x30, neighbour flag P+0x2C, first pass P+0x48, keep P+0x4C, pending P+0x50. */
#include "world/LandscapeHeightSmoothing.hpp"

#include "editing/EditingWrappedRange.hpp"
#include "views/HexSpiral.hpp"
#include "world/HeightSmoothing.hpp"
#include "world/MapTerrain.hpp"
#include "world/WorldBrushSupport.hpp"

namespace editor {
namespace world {

namespace {

/* the state that 0x41F200 keeps between the cells of its rings (names are guesses) */
struct RingState {
    int32_t x = 0;
    int32_t y = 0;
    int32_t ring = 1;        /* P+0x28: the ring that is walked, starting at 1 */
    bool firstPass = true;   /* P+0x48: the neighbour test runs in the first pass of a ring only */
    bool changed = false;    /* P+0x30: a cell of this pass reached the neighbour test or changed */
    bool keep = false;       /* P+0x4C: a height changed in this ring */
    bool pending = false;    /* P+0x50: a cell with a mark 2, 4 or 8 was met in this ring */
};

enum class CellStep { Next, Abort };

int32_t LargerOf(int32_t first, int32_t second) { return first > second ? first : second; }
int32_t SmallerOf(int32_t first, int32_t second) { return first < second ? first : second; }

void SetMarkBits(int32_t cell, uint8_t bits) {
    SmoothingMarks()[cell] = static_cast<uint8_t>(SmoothingMarks()[cell] | bits);
}

void ClearLowestMarkBit(int32_t cell) {
    SmoothingMarks()[cell] = static_cast<uint8_t>(SmoothingMarks()[cell] & 0xFE);
}

/* 0x428640 with the ring's arguments: origin ring - 1, second origin x, size y, the position and the offset of the cell */
bool RingRangeContains(const RingState &state, int32_t position, int32_t offset) {
    return editing::S4R_WrappedRangeContains(state.ring - 1, state.x, state.y, position, offset) != 0;
}

/* the block at 0x41F4E9: the four marked neighbours (mark bits 3 == 1) that the ring range test does not hold lose the
 * lowest mark bit, each only when it is in the map (the above-left and below-right ones also check their column) */
void ClearUnsupportedMarks(const RingState &state, int32_t cell, int32_t cellX, int32_t cellY) {
    int32_t width = MapWidth();
    if (InMap(cellY - 1)) {
        if (InMap(cellX - 1) && (SmoothingMarks()[cell - width - 1] & 3) == 1 &&
            !RingRangeContains(state, cellX - 1, cellY - 1))
            ClearLowestMarkBit(cell - width - 1);
        if ((SmoothingMarks()[cell - width] & 3) == 1 && !RingRangeContains(state, cellX, cellY - 1))
            ClearLowestMarkBit(cell - width);
    }
    if (InMap(cellY + 1)) {
        if (InMap(cellX + 1) && (SmoothingMarks()[cell + width + 1] & 3) == 1 &&
            !RingRangeContains(state, cellX + 1, cellY + 1))
            ClearLowestMarkBit(cell + width + 1);
        if ((SmoothingMarks()[cell + width] & 3) == 1 && !RingRangeContains(state, cellX, cellY + 1))
            ClearLowestMarkBit(cell + width);
    }
}

/* one cell of a ring (the loop body at 0x41F25E to 0x41F8FB; the early exits at 0x41F8FB are Next, the jump to 0x41F918 is
 * Abort) */
CellStep SmoothCell(RingState &state, int32_t cellX, int32_t cellY) {
    int32_t width = MapWidth();
    int32_t cell = cellY * width + cellX;

    if ((SmoothingMarks()[cell] & 0x0E) != 0)
        state.pending = true;
    if ((SmoothingMarks()[cell] & 0x03) != 0)
        return CellStep::Next;

    /* the type and the height: a type above 8 (not water) is raised to height 1 when flat; a type up to 8 is lowered to 0 */
    GroundCell &ground = Ground()[cell];
    if (ground.type > 8) {
        if (ground.height == 0) {
            UndoLog()->Append(cell, 0, 0);
            ground.height = 1;
            UpdateCell(cell);
            SetMarkBits(cell, 0x02);
        }
    } else if (ground.height != 0) {
        UndoLog()->Append(cell, 0, ground.height);
        ground.height = 0;
        UpdateCell(cell);
        SetMarkBits(cell, 0x02);
        return CellStep::Next;
    }

    /* the first pass of a ring: the cell is tested only when a neighbour of the row below is marked 2, or one of the cells
     * above or below-right is (the flag at P+0x2C) */
    if (state.firstPass) {
        state.changed = true;
        bool flag = false;
        if (InMap(cellY - 1)) {
            if (InMap(cellX - 1) && (SmoothingMarks()[cell - width - 1] & 0x02) != 0)
                flag = true;
            if ((SmoothingMarks()[cell - width] & 0x02) != 0)
                flag = true;
        }
        bool belowMarked = false;
        if (InMap(cellY + 1)) {
            if (InMap(cellX + 1) && (SmoothingMarks()[cell + width + 1] & 0x02) != 0)
                flag = true;
            belowMarked = (SmoothingMarks()[cell + width] & 0x02) != 0;
        }
        if (!belowMarked && !flag)
            return CellStep::Next;
    }

    uint8_t highestAbove = 0;
    uint8_t lowestAbove = 0;
    uint8_t highestBelow = 0;
    uint8_t lowestBelow = 0;
    HeightSmoothing::NeighbourRangesOfMarked(cell, cellX, cellY, &highestAbove, &lowestAbove, &highestBelow, &lowestBelow);
    int32_t height = Ground()[cell].height;

    if (height != highestAbove && height != highestBelow) {
        if (LargerOf(highestAbove, lowestAbove) - SmallerOf(highestBelow, lowestBelow) > 12 ||
            LargerOf(highestBelow, lowestBelow) - SmallerOf(highestAbove, lowestAbove) > 12) {
            ClearUnsupportedMarks(state, cell, cellX, cellY);
            SetMarkBits(cell, 0x02);
            state.changed = true;
            HeightSmoothing::NeighbourRangesOfMarked(cell, cellX, cellY, &highestAbove, &lowestAbove, &highestBelow,
                                                     &lowestBelow);
        }
    }

    /* the room of the height: up (P+0x3C) and down (P+0x2C) from the ranges before MapTerrain refreshes them */
    int32_t up = SmallerOf(height - highestBelow + 5, height - highestAbove + 7);
    int32_t down = SmallerOf(lowestBelow - height + 7, lowestAbove - height + 5);
    MapTerrain::NeighbourHeightRanges(cell, cellX, cellY, &highestAbove, &lowestAbove, &highestBelow, &lowestBelow);
    int32_t upAfter = SmallerOf(height - highestBelow + 5, height - highestAbove + 7);
    int32_t downAfter = SmallerOf(lowestBelow - height + 7, lowestAbove - height + 5);

    if (downAfter < 0 || upAfter < 0) {
        if ((CellInformation()[cell].flags & 0x08) != 0 || (CellFlags()[cell] & 0x03) != 0)
            return CellStep::Abort;
        if (downAfter < upAfter) {
            if (downAfter < 0)
                height += down;
        } else if (upAfter < 0) {
            height -= up;
        }
        if (height > 0xE1)
            height = 0xE1;
        else if (height < 0)
            height = 0;
        UndoLog()->Append(cell, 0, Ground()[cell].height);
        Ground()[cell].height = static_cast<uint8_t>(height);
        UpdateCell(cell);
        state.changed = true;
        state.keep = true;
        SetMarkBits(cell, 0x01);
    }

    /* the final check of the cell against its refreshed neighbour ranges */
    HeightSmoothing::NeighbourRangesOfMarked(cell, cellX, cellY, &highestAbove, &lowestAbove, &highestBelow, &lowestBelow);
    if (height == highestAbove || height == highestBelow)
        return CellStep::Next;
    if (LargerOf(highestAbove, lowestAbove) - SmallerOf(highestBelow, lowestBelow) > 12)
        return CellStep::Abort;
    if (LargerOf(highestBelow, lowestBelow) - SmallerOf(highestAbove, lowestAbove) > 12)
        return CellStep::Abort;
    return CellStep::Next;
}

} // namespace

int32_t CC_CDECL LandscapeHeightSmoothing::Smooth(int32_t x, int32_t y) {
    RingState state;
    state.x = x;
    state.y = y;
    int32_t ringCells = 6;

    for (;;) {
        /* one pass over the cells of the ring: the spiral restarts at the centre with the ring as the radius */
        int32_t offsetX = 0;
        int32_t offsetY = 0;
        views::S4R_NextSpiralOffset(&offsetX, &offsetY, state.ring);
        state.changed = false;
        bool aborted = false;
        for (int32_t i = 0; i < ringCells; ++i) {
            views::S4R_NextSpiralOffset(&offsetX, &offsetY, 0);
            int32_t cellX = offsetX + x;
            int32_t cellY = offsetY + y;
            if (!InMap(cellX, cellY))
                continue;
            if (SmoothCell(state, cellX, cellY) == CellStep::Abort) {
                aborted = true;
                break;
            }
        }
        state.firstPass = false;

        /* something changed in this pass and nothing failed: the same ring is walked again */
        if (state.changed && !aborted)
            continue;

        ++state.ring;
        if (state.keep || state.pending) {
            if (aborted) {
                UndoLog()->ReleaseBuffer();
                return 0;
            }
            ringCells = 6 * state.ring;
            state.keep = false;
            state.pending = false;
            state.firstPass = true;
            continue;
        }
        if (aborted) {
            UndoLog()->ReleaseBuffer();
            return 0;
        }
        return 1;
    }
}

} // namespace world
} // namespace editor
