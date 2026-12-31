/* PlacementTail.cpp - the shared tail of 0x4182F0 (see PlacementTail.hpp). Listing 0x41AA2C to 0x41AB44 and 0x41AD80,
 * checked against the listing. Every call here passes its arguments in the order of the pushes of the listing. */

#include "placement/PlacementTail.hpp"

#include <stdint.h>

#include "Original.hpp"
#include "world/LandscapeHeightSmoothing.hpp"
#include "world/LandscapeSmoothing.hpp"
#include "world/MapTerrain.hpp"
#include "mapsupport/MapSupportGlobals.hpp"
#include "objects/ObjectEntryLog.hpp"
#include "world/WorldBrushSupport.hpp"
#include "world/WorldMapGlobals.hpp"

namespace editor {
namespace placement {

namespace {

/* 0x48DB2C: the byte buffer that the placement clears (W * W bytes); the original reads the pointer stored there */
inline uint8_t *ClearedBuffer() { return OriginalGlobal<uint8_t *>(0x48DB2C); }

/* 0x41E2E0 (Spread, cdecl; the caller pops 12): mapX, mapY, and the out value */
int32_t Spread(int32_t mapX, int32_t mapY, int32_t *outValue) {
    return world::LandscapeSmoothing::Spread(mapX, mapY, outValue);
}

/* 0x41F200 (Smooth, cdecl; the caller pops 8): mapX, mapY */
int32_t Smooth(int32_t mapX, int32_t mapY) {
    return world::LandscapeHeightSmoothing::Smooth(mapX, mapY);
}

/* 0x41DF50 (SettleHeights, cdecl; the caller pops 12): the three out values */
void SettleHeights(int32_t *oneSide, int32_t *bothSides, int32_t *noRoomCount) {
    world::MapTerrain::SettleHeights(oneSide, bothSides, noRoomCount);
}

} // namespace

/* 0x41AA2C to 0x41AB44 (see PlacementTail.hpp) */
PlacementTailExit FinishPlacement(PlacementFrame &frame) {
    /* 0x41AA2C to 0x41AA43: a pending pair goes back to the pair loop when no tool failed */
    if ((frame.pairX != 0 || frame.pairY != 0) && world::ToolFailed() == 0) {
        return PlacementTailExit::ContinuePairLoop;
    }

    /* 0x41AA49 to 0x41AA8B: Spread of the marked cells; a zero result fails the tool */
    const int32_t markBufferClearPending = frame.markBufferClearPending;
    frame.tooSteepOneSide = 0;
    if (markBufferClearPending != 0 && world::ToolFailed() == 0) {
        if (Spread(frame.mapX, frame.mapY, &frame.tooSteepOneSide) == 0) {
            world::ToolFailed() = 1;
        }
    }

    /* 0x41AA8D to 0x41AAF0: the height call, skipped when neither the marker nor the out value is set */
    if (frame.cellChangedMarker != 0 || frame.tooSteepOneSide != 0) {
        if (world::ToolFailed() == 0) {
            if (frame.stateDword == 0) {
                if (Smooth(frame.mapX, frame.mapY) == 0) {
                    world::ToolFailed() = 1;
                }
            } else {
                SettleHeights(&frame.tooSteepOneSide, &frame.tooSteepBothSides, &frame.noRoomCount);
            }
        }
    }

    /* 0x41AAF0 to 0x41AB15: the clear of the buffer when the marker or the pending clear is set (W * W bytes) */
    if (frame.cellChangedMarker != 0 || markBufferClearPending != 0) {
        const int32_t width = mapsupport::MapWidth();
        uint8_t *buffer = ClearedBuffer();
        for (int32_t index = 0; index < width * width; ++index) {
            buffer[index] = 0;
        }
    }

    /* 0x41AB17 to 0x41AB2C: release the undo buffer when the flag or the failure asks for it; both paths return -1 */
    if (frame.releaseFlag != 0 || world::ToolFailed() != 0) {
        world::UndoLog()->ReleaseBuffer();
    }
    return PlacementTailExit::ReturnMinusOne;
}

} // namespace placement
} // namespace editor
