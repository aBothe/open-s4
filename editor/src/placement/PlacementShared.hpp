/* PlacementShared.hpp - helpers that the key groups of 0x4182F0 (the placement of the selected tool) share: the byte grid
 * of the stroke (0x48DB2C), its clear (W * W bytes) and the cell gate of 0x418F41 (a cell with an owner, a blocking flag
 * or the bit 8 leaves the key path with the release flag set, see PlacementFrame.hpp). */
#pragma once

#include <stdint.h>

#include "Original.hpp"
#include "mapsupport/MapSupportGlobals.hpp"
#include "objects/ObjectGlobals.hpp"
#include "tools/ToolGlobals.hpp"

namespace editor {
namespace placement {

/* 0x4571AC: the ground value of the last left button cell (set by the setup and the stroke, read by the left press; 1 when
 * the cell is off the map or its ground is 0; guess) */
inline int32_t &LastCellGround() {
    static int32_t ground = 1;
    return ground;
}

/* 0x48DB2C: the byte grid of the stroke, one byte per cell; the original reads the pointer stored there */
inline uint8_t *StrokeByteGrid() { return OriginalGlobal<uint8_t *>(0x48DB2C); }

/* the clear of the stroke's byte grid: the W * W bytes (0x41910D..0x41911A and the same loops of the other keys) */
inline void ClearStrokeByteGrid() {
    const int32_t width = mapsupport::MapWidth();
    uint8_t *buffer = StrokeByteGrid();
    for (int32_t index = 0; index < width * width; ++index) {
        buffer[index] = 0;
    }
}

/* the gate of 0x418F41 (also 0x418F41 of the river keys): cell record byte 2 with bit 8, cell record byte 0 nonzero, or
 * 0x48DB20 with bit 1 or 2 set. The exit 0x419578 sets the release flag and the tail runs. */
inline bool GateBlocks(int32_t cell) {
    constexpr uint8_t kBlockedBit = 8;
    const uint8_t *cellRecord = objects::CellInfoGrid() + 4 * cell;
    if ((cellRecord[2] & kBlockedBit) != 0) {
        return true;
    }
    if (cellRecord[0] != 0) {
        return true;
    }
    return (tools::CellFlagsGlobal()[cell] & 3) != 0;
}

} // namespace placement
} // namespace editor
