/* PlacementNeighbourHeightKeys.cpp - the key path of 0x4182F0 for the neighbour height keys 0xE3 to 0xE8 (see
 * PlacementNeighbourHeightKeys.hpp).
 * Listing: 0x419585 (0xE3), 0x419841 (0xE7), 0x419A91 (0xE5), 0x419CE5 (0xE4), 0x419F38 (0xE8), 0x41A192 (0xE6): the gate
 * (cell record byte 2 bit 8 and ground type byte 1 above 8 leave without a change), the neighbour call (0x41DD00 for the
 * lowest, 0x41DE20 for the highest), the step of the height, then the shared tail 0x419601 to 0x41983C: the height record
 * (tag 0), the height, the engine update of the cell and its neighbours, the ground type from the height (tag 1, byte 1),
 * the stroke's byte grid bit 8, Spread (0x41E2E0) and the clear of the grid. Each arm reads the neighbour heights as bytes
 * (the and 0xFF of the listing). */

#include "placement/PlacementNeighbourHeightKeys.hpp"

#include <stdint.h>

#include "Original.hpp"
#include "objects/ObjectGlobals.hpp"
#include "placement/PlacementShared.hpp"
#include "world/LandscapeSmoothing.hpp"
#include "world/MapTerrain.hpp"
#include "world/WorldBrushSupport.hpp"

namespace editor {
namespace placement {

namespace {

/* 0x46C904: the flag that lets a height change go on to the ground type (name unknown; the listing only tests it) */
int32_t GroundTypeFlag() {
    return OriginalGlobal<int32_t>(0x46C904);
}

/* the height above which the arms raise no further (0xE1), and the lowest height the arms lower to (1) */
constexpr int32_t kHighestRaisedHeight = 0xE1;
constexpr int32_t kLowestLoweredHeight = 1;

/* 0x419702 to 0x41975B: the ground type that a height gives (0 gives 7, 0x96 and above 0x80, below 0x50 0x10, else 0x20) */
uint8_t GroundTypeOfHeight(int32_t height) {
    if (height == 0) {
        return 7;
    }
    if (height >= 0x96) {
        return 0x80;
    }
    if (height < 0x50) {
        return 0x10;
    }
    return 0x20;
}

/* the ground types whose change leaves the key at once (the byte table of 0x4196EA sends the index k - 0x10 to 0x41AA2C
 * for the indices 0, 1, 0x10, 0x11, 0x13, 0x70 and 0x71) */
bool LeavesBeforeGroundType(uint8_t groundType) {
    switch (groundType) {
    case 0x10:
    case 0x11:
    case 0x20:
    case 0x21:
    case 0x23:
    case 0x80:
    case 0x81:
        return true;
    default:
        return false;
    }
}

/* the lowest of the neighbour heights of the cell, as the listing computes it: the lowest above (+ 5 from the height) and
 * the lowest below (+ 7 from the height); the smaller of the two is the limit of a raise (0x419585 to 0x4195EC) */
int32_t RaiseLimit(int32_t cell, int32_t pointX, int32_t pointY, int32_t height) {
    uint8_t lowestAbove = 0;
    uint8_t lowestBelow = 0;
    world::MapTerrain::LowestNeighbourHeights(cell, pointX, pointY, &lowestAbove, &lowestBelow);
    const int32_t above = static_cast<int32_t>(lowestAbove) - height + 5;
    const int32_t below = static_cast<int32_t>(lowestBelow) - height + 7;
    return below < above ? below : above;
}

/* the highest of the neighbour heights: the highest above (+ 7) and the highest below (+ 5) against the height; the
 * smaller of the two is the limit of a lowering (0x419CE5 to 0x419D5A) */
int32_t LowerLimit(int32_t cell, int32_t pointX, int32_t pointY, int32_t height) {
    uint8_t highestAbove = 0;
    uint8_t highestBelow = 0;
    world::MapTerrain::HighestNeighbourHeights(cell, pointX, pointY, &highestAbove, &highestBelow);
    const int32_t above = height - static_cast<int32_t>(highestAbove) + 7;
    const int32_t below = height - static_cast<int32_t>(highestBelow) + 5;
    return below < above ? below : above;
}

/* the height after a raise by step, clamped to 0xE1 (cmp ebx, 0xE1 of the tail) */
int32_t RaisedHeight(int32_t height, int32_t step) {
    const int32_t raised = height + step;
    return raised > kHighestRaisedHeight ? kHighestRaisedHeight : raised;
}

/* the height after a lowering by step, clamped to 1 from below (cmp ebx, 1 of the arms) */
int32_t LoweredHeight(int32_t height, int32_t step) {
    const int32_t lowered = height - step;
    return lowered < kLowestLoweredHeight ? kLowestLoweredHeight : lowered;
}

} // namespace

/* 0x419585 to 0x41983C and 0x419A91 to 0x41A21D (see the header) */
void PlaceNeighbourHeightKey(PlacementFrame &frame, int32_t cell, int32_t pointX, int32_t pointY) {
    const int32_t toolKey = frame.toolKey;
    if (toolKey < 0xE3 || toolKey > 0xE8) {
        return;
    }
    /* the gate of every arm: bit 8 of the cell record byte 2 and a ground type above 8 (the arms do not set the release
     * flag; they leave the key path) */
    const uint8_t *cellRecord = objects::CellInfoGrid() + 4 * cell;
    uint8_t *groundRecord = objects::GroundGrid() + 4 * cell;
    if ((cellRecord[2] & 8) != 0) {
        return;
    }
    if (groundRecord[1] <= 8) {
        return;
    }

    /* the new height of the cell: the arm's step of the listing */
    const int32_t oldHeight = groundRecord[0];
    int32_t newHeight = oldHeight;
    switch (toolKey) {
    case 0xE3: { /* 0x419585: lowest neighbours, raised by the whole limit */
        const int32_t limit = RaiseLimit(cell, pointX, pointY, oldHeight);
        if (limit <= 0) {
            return;
        }
        newHeight = RaisedHeight(oldHeight, limit);
        break;
    }
    case 0xE5: { /* 0x419A91: lowest neighbours, raised by at most one */
        const int32_t limit = RaiseLimit(cell, pointX, pointY, oldHeight);
        if (limit <= 0) {
            return;
        }
        newHeight = RaisedHeight(oldHeight, limit > 1 ? 1 : limit);
        break;
    }
    case 0xE7: { /* 0x419841: lowest neighbours, raised by half the limit (cdq and sar 1 of the listing) */
        const int32_t limit = RaiseLimit(cell, pointX, pointY, oldHeight);
        if (limit <= 0) {
            return;
        }
        newHeight = RaisedHeight(oldHeight, limit / 2);
        break;
    }
    case 0xE4: { /* 0x419CE5: highest neighbours, lowered by the whole limit */
        const int32_t limit = LowerLimit(cell, pointX, pointY, oldHeight);
        if (limit <= 0) {
            return;
        }
        newHeight = LoweredHeight(oldHeight, limit);
        break;
    }
    case 0xE6: { /* 0x41A192: highest neighbours, lowered by at most one */
        const int32_t limit = LowerLimit(cell, pointX, pointY, oldHeight);
        if (limit <= 0) {
            return;
        }
        newHeight = LoweredHeight(oldHeight, limit > 1 ? 1 : limit);
        break;
    }
    case 0xE8: { /* 0x419F38: highest neighbours, lowered by half the limit (neg of the sar 1 of the listing) */
        const int32_t limit = LowerLimit(cell, pointX, pointY, oldHeight);
        if (limit <= 0) {
            return;
        }
        newHeight = LoweredHeight(oldHeight, limit / 2);
        break;
    }
    default:
        return;
    }

    /* 0x419601 to 0x41960B: the height is recorded (tag 0, the old height), then set */
    objects::RecordChange(static_cast<uint32_t>(cell), 0, static_cast<uint32_t>(oldHeight));
    groundRecord[0] = static_cast<uint8_t>(newHeight);

    /* 0x419610 to 0x419674 and 0x419679 to 0x4196C1: the engine is told about the cell and its neighbours */
    world::UpdateCellAndNeighbours(cell);

    /* 0x4196C4 to 0x4196F5 and the table of 0x4196EA: the ground type of the cell before the change; some types leave */
    const uint8_t groundType = groundRecord[1];
    if (LeavesBeforeGroundType(groundType)) {
        return;
    }
    if (GroundTypeFlag() == 0) {
        return;
    }

    /* 0x419702 to 0x419723: the ground type that the new height gives; the same type leaves */
    const uint8_t newGroundType = GroundTypeOfHeight(newHeight);
    if (newGroundType == groundType) {
        return;
    }

    /* 0x41972B to 0x41976E: the ground type is recorded (tag 1, the old type), set, and the engine is told about the cell
     * and its neighbours again */
    objects::RecordChange(static_cast<uint32_t>(cell), 1, groundType);
    groundRecord[1] = newGroundType;
    world::UpdateCellAndNeighbours(cell);

    /* 0x4197FA to 0x419811: bit 8 of the stroke's byte grid, then Spread without an out value; a zero result fails the
     * tool (0x4858DC) */
    StrokeByteGrid()[cell] = static_cast<uint8_t>(StrokeByteGrid()[cell] | 8);
    if (world::LandscapeSmoothing::Spread(pointX, pointY, nullptr) == 0) {
        world::ToolFailed() = 1;
    }

    /* 0x41981D to 0x41983C: the stroke's byte grid is cleared (W * W bytes), then the key leaves */
    ClearStrokeByteGrid();
}

} // namespace placement
} // namespace editor
