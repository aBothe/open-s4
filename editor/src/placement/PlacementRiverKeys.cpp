/* PlacementRiverKeys.cpp - the key path of 0x4182F0 for the river keys 0xD3 to 0xD6 (see PlacementRiverKeys.hpp).
 * Checked against the listing 0x418F41 to 0x41916E and 0x419578 to 0x419585. The cell record is four bytes per cell
 * (0x48DB1C: byte 0 the owner, byte 2 flags, byte 3 the owner's kind), the ground record four bytes per cell (0x48DB18:
 * byte 0 and byte 1 = the ground type); the flag byte grid is 0x48DB20 and the byte grid of the stroke 0x48DB2C (one byte
 * per cell each). */

#include "placement/PlacementRiverKeys.hpp"

#include <stdint.h>

#include "Original.hpp"
#include "mapsupport/MapSupportGlobals.hpp"
#include "objects/ObjectGlobals.hpp"
#include "tools/NeighbourCells.hpp"
#include "tools/ToolGlobals.hpp"
#include "world/LandscapeSmoothing.hpp"
#include "world/MapTerrain.hpp"
#include "world/WorldBrushSupport.hpp"

namespace editor {
namespace placement {

namespace {

/* the undo tags of the changes of this path: 7 for the owner byte, 1 for the ground type, 3 for the flag byte, 0 for the
 * ground's first byte */
constexpr uint32_t kOwnerByteUndoTag = 7;
constexpr uint32_t kGroundTypeUndoTag = 1;
constexpr uint32_t kFlagByteUndoTag = 3;
constexpr uint32_t kGroundFirstByteUndoTag = 0;

/* the river keys: 0xD3 gives the ground type 0x60, and each following key the next one (switch L at 0x418F75) */
constexpr int32_t kFirstRiverKey = 0xD3;
constexpr uint8_t kFirstRiverGround = 0x60;

/* the bit 8: tested in cell record byte 2 by the gate (0x418F41), and set in the byte grid of 0x48DB2C (0x418FDA) */
constexpr uint8_t kBlockedBit = 8;

/* 0x48DB2C: the byte grid of the stroke (W * W bytes); the original reads the pointer stored there */
inline uint8_t *StrokeByteGrid() { return OriginalGlobal<uint8_t *>(0x48DB2C); }

/* 0x46CE60: the GfxEngine object (the `this` of the engine calls) */
inline void *GfxEngineObject() { return OriginalGlobal<void *>(0x46CE60); }

/* 0x445074 with one cell argument: the engine's UpdateWorldPosition (stdcall, the engine first; import slot) */
void UpdateWorldPosition(int32_t cell) {
    OriginalGlobal<void(CC_STDCALL *)(void *, int32_t)>(0x445074)(GfxEngineObject(), cell);
}

/* the gate of 0x418F41: cell record byte 2 with bit 8, cell record byte 0 nonzero, or 0x48DB20 with bit 1 or 2 set. The
 * exit 0x419578 sets the release flag and the tail runs */
bool GateBlocks(int32_t cell) {
    const uint8_t *cellRecord = objects::CellInfoGrid() + 4 * cell;
    if ((cellRecord[2] & kBlockedBit) != 0) {
        return true;
    }
    if (cellRecord[0] != 0) {
        return true;
    }
    return (tools::CellFlagsGlobal()[cell] & 3) != 0;
}

/* 0x419126 to 0x419159: the ground's first byte is set to 1 when it is zero; the change is recorded with the tag 0, and
 * only the cell itself is updated in the engine (0x419150 to 0x419157, not the six neighbours) */
void StampGroundFirstByte(int32_t cell) {
    uint8_t *groundRecord = objects::GroundGrid() + 4 * cell;
    if (groundRecord[0] != 0) {
        return;
    }
    objects::RecordChange(static_cast<uint32_t>(cell), kGroundFirstByteUndoTag, 0);
    groundRecord[0] = 1;
    UpdateWorldPosition(cell);
}

} // namespace

/* 0x418F41 to 0x41916E for the river keys (see the header) */
void PlaceRiverKey(PlacementFrame &frame, int32_t cell, int32_t pointX, int32_t pointY) {
    /* 0x418F41 to 0x418F69: the gate; a blocked cell exits with the release flag set (0x419578) */
    if (GateBlocks(cell)) {
        frame.releaseFlag = 1;
        return;
    }

    /* 0x418F75 to 0x418FA5: the river ground type of the key, then the check of 0x41F010 (CanExtendRiver, cdecl) */
    const uint8_t groundValue = static_cast<uint8_t>(kFirstRiverGround + (frame.toolKey - kFirstRiverKey));
    if (world::MapTerrain::CanExtendRiver(pointX, pointY, cell) == 0) {
        return;
    }

    /* 0x418FB5 to 0x418FD0: the owner byte is recorded and cleared; then bit 8 is set in the byte grid of 0x48DB2C
     * (0x418FDA to 0x418FE5) */
    uint8_t *cellRecord = objects::CellInfoGrid() + 4 * cell;
    objects::RecordChange(static_cast<uint32_t>(cell), kOwnerByteUndoTag, cellRecord[3]);
    cellRecord[3] = 0;
    StrokeByteGrid()[cell] = static_cast<uint8_t>(StrokeByteGrid()[cell] | kBlockedBit);

    /* 0x418FE8 to 0x419003: the ground type of the cell is recorded, then set; the engine is told about the cell and its
     * six neighbours (0x41901E to 0x4190A3) */
    uint8_t *groundRecord = objects::GroundGrid() + 4 * cell;
    objects::RecordChange(static_cast<uint32_t>(cell), kGroundTypeUndoTag, groundRecord[1]);
    groundRecord[1] = groundValue;
    objects::UpdateWorldAround(cell);

    /* 0x4190A5 to 0x4190D4: the flag byte is recorded, then set to bit 4 of the ground type's table value (0x485130) */
    objects::RecordChange(static_cast<uint32_t>(cell), kFlagByteUndoTag, cellRecord[2]);
    cellRecord[2] = static_cast<uint8_t>((tools::GroundTypeFlagByte(groundValue) >> 4) & 1);

    /* 0x4190D8 to 0x41911E: a stroke with stateDword set smooths the cell (Spread, cdecl, no out value) and clears the
     * byte grid (W * W bytes); a failed Spread fails the tool. Without it the clear is marked for the tail (0x41911E) */
    if (frame.stateDword != 0) {
        if (world::LandscapeSmoothing::Spread(pointX, pointY, nullptr) == 0) {
            world::ToolFailed() = 1;
        }
        const int32_t width = mapsupport::MapWidth();
        uint8_t *buffer = StrokeByteGrid();
        for (int32_t index = 0; index < width * width; ++index) {
            buffer[index] = 0;
        }
    } else {
        frame.markBufferClearPending = 1;
    }

    StampGroundFirstByte(cell);
}

} // namespace placement
} // namespace editor
