/* PlacementGroundKeys.cpp - the key path of 0x4182F0 for the ground keys of the first group (see PlacementGroundKeys.hpp).
 * Listing 0x419265 to 0x419299 (the gate and the nested switch M, table 0x41AF94 with its entries 0 to 9, 0xF, 0x11 to 0x18;
 * the entries 0xA to 0xE and 0x10 are reached by no key), 0x419387 to 0x4194F8 (the dark land, the owner, the ground, the
 * flag byte, the stroke's smoothing or mark, the first ground byte), and the exits 0x419578 and 0x41AA2C.
 * The ground value of a key is the value that the M switch loads into ebx. */

#include "placement/PlacementGroundKeys.hpp"

#include <stdint.h>

#include "mapsupport/MapSupportGlobals.hpp"
#include "objects/ObjectGlobals.hpp"
#include "placement/PlacementShared.hpp"
#include "tools/NeighbourCells.hpp"
#include "world/LandscapeSmoothing.hpp"
#include "world/WorldBrushSupport.hpp"

namespace editor {
namespace placement {

namespace {

/* the ground value that the nested switch M (0x419299) loads for each key of this group; the M entries that no key
 * reaches (0xA to 0xE and 0x10) are not here. The keys are 0xC9 + k of switch A (the M index is k). */
int32_t GroundValueOfKey(int32_t toolKey) {
    switch (toolKey) {
    case 0xC9: return 0x10;
    case 0xCA: return 0x18;
    case 0xCB: return 0x12;
    case 0xCC: return 0x1C;
    case 0xCD: return 0x1D;
    case 0xCE: return 0x40;
    case 0xCF: return 0x20;
    case 0xD0: return 0x50;
    case 0xD1: return 0x90;
    case 0xD2: return 0x80;
    case 0xD8: return 0x30;
    case 0xDA: return 0x00;
    case 0xDB: return 0x01;
    case 0xDC: return 0x02;
    case 0xDD: return 0x03;
    case 0xDE: return 0x04;
    case 0xDF: return 0x05;
    case 0xE0: return 0x06;
    case 0xE1: return 0x07;
    default: return 0;
    }
}

} // namespace

/* 0x419265 to 0x41AA2C for the ground keys of this group (see the header) */
void PlaceGroundKey(PlacementFrame &frame, int32_t cell, int32_t pointX, int32_t pointY) {
    /* 0x419265 to 0x41928A: the gate; a blocked cell exits with the release flag set (0x419578) */
    if (GateBlocks(cell)) {
        frame.releaseFlag = 1;
        return;
    }
    const int32_t groundValue = GroundValueOfKey(frame.toolKey);

    /* 0x419387 to 0x4193E4: a type that cannot carry the dark land takes it off the cell (the undo tag 0xD, SetDarkLand) */
    world::RemoveDarkLand(cell, static_cast<uint32_t>(groundValue));

    /* 0x4193E4 to 0x419415: the owner kind byte is recorded (tag 7) and cleared; bit 8 is set in the stroke's byte grid */
    uint8_t *cellRecord = objects::CellInfoGrid() + 4 * cell;
    uint8_t *groundRecord = objects::GroundGrid() + 4 * cell;
    objects::RecordChange(static_cast<uint32_t>(cell), 7, cellRecord[3]);
    cellRecord[3] = 0;
    StrokeByteGrid()[cell] = static_cast<uint8_t>(StrokeByteGrid()[cell] | 8);

    /* 0x419418 to 0x419444: the ground type is recorded (tag 1), set, and the engine is told about the cell */
    objects::RecordChange(static_cast<uint32_t>(cell), 1, groundRecord[1]);
    groundRecord[1] = static_cast<uint8_t>(groundValue);
    world::UpdateCell(cell);

    /* 0x419444 to 0x419476: the flag byte is recorded (tag 3) and set to bit 4 of the ground type's table value */
    objects::RecordChange(static_cast<uint32_t>(cell), 3, cellRecord[2]);
    cellRecord[2] = static_cast<uint8_t>((tools::GroundTypeFlagByte(static_cast<uint8_t>(groundValue)) >> 4) & 1);

    /* 0x41947A to 0x4194C8: with stateDword a Spread (no out value) and the clear of the byte grid, which marks the cell;
     * without it the clear is marked for the tail */
    if (frame.stateDword != 0) {
        if (world::LandscapeSmoothing::Spread(pointX, pointY, nullptr) == 0) {
            world::ToolFailed() = 1;
        }
        ClearStrokeByteGrid();
        frame.cellChangedMarker = 1;
    } else {
        frame.markBufferClearPending = 1;
    }

    /* 0x4194D0 to 0x4194DD: a failed tool or a stroke with stateDword ends here */
    if (world::ToolFailed() != 0 || frame.stateDword != 0) {
        return;
    }

    /* 0x4194EC to 0x419529: the first ground byte of the cell: zero and a type above 8 set it to 1 (tag 0); nonzero and a
     * type of 8 or less clears it and marks the cell (bit 2 of the byte grid) */
    if (groundRecord[0] == 0) {
        if (groundValue <= 8) {
            return;
        }
        objects::RecordChange(static_cast<uint32_t>(cell), 0, 0);
        groundRecord[0] = 1;
        world::UpdateCell(cell);
        return;
    }
    if (groundValue > 8) {
        return;
    }
    objects::RecordChange(static_cast<uint32_t>(cell), 0, groundRecord[0]);
    groundRecord[0] = 0;
    world::UpdateCell(cell);
    frame.cellChangedMarker = 1;
    StrokeByteGrid()[cell] = static_cast<uint8_t>(StrokeByteGrid()[cell] | 2);
}

} // namespace placement
} // namespace editor
