/* PlaceMapTool.cpp - 0x4182F0 for the tool keys 0x12D to 0x135 and 0x190 to 0x195 (see PlaceMapTool.hpp).
 * Listing: the compare chain 0x418479 to 0x41882A (no key of this file matches, so it falls to the pair loop), the pair loop
 * 0x41881F to 0x418917 (read the pair, the walk 0x418854 to 0x4188C4, the point and its bounds), the dispatch 0x41A47F,
 * and the shared tail 0x41AA2C (PlacementTail.cpp). */

#include "placement/PlaceMapTool.hpp"

#include <stdint.h>

#include "Original.hpp"
#include "editing/EditingRandomSequence.hpp"
#include "mapsupport/MapSupportGlobals.hpp"
#include "placement/PlacementFrame.hpp"
#include "placement/PlacementMapToolKeys.hpp"
#include "placement/PlacementSetup.hpp"
#include "placement/PlacementTail.hpp"
#include "placement/PlacementTailExit.hpp"

namespace editor {
namespace placement {

namespace {

/* 0x46C8E0: a flag that enables the random walk of a stroke's pairs (0x418854; nonzero enables). The name is a guess from
 * its use: nothing else in the editor's sources reads it yet. */
inline int32_t &WalkEnabledFlag() { return OriginalGlobal<int32_t>(0x46C8E0); }

/* the keys that PlaceMapTool handles: the kind keys and the clear key, then the remove-or-add key and the set-value keys */
bool IsMapToolKey(int32_t toolKey) {
    return (toolKey >= 0x12D && toolKey <= 0x135) || (toolKey >= 0x190 && toolKey <= 0x195);
}

/* 0x41882A to 0x418842: reads the next (dx, dy) pair from the pair pointer and advances it; the pair is kept in the frame */
void ReadNextPair(PlacementFrame &frame) {
    const uint8_t rawX = frame.pairPointer[0];
    const uint8_t rawY = frame.pairPointer[1];
    frame.pairPointer += 2;
    frame.pairX = rawX;
    frame.pairY = rawY;
}

/* 0x41886E to 0x4188C4: the random walk of the pair. Each round draws a bit; with a 1 it draws a second bit: 1 moves dx and 0
 * moves dy, then a third bit picks the sign (1 adds one, 0 subtracts one; both wrap as bytes). Rounds repeat until the pair is
 * not (0, 0). */
void WalkPairUntilNonzero(PlacementFrame &frame) {
    do {
        if (editing::RandomSequence::NextBit() != 0) {
            if (editing::RandomSequence::NextBit() != 0) {
                const bool increase = editing::RandomSequence::NextBit() != 0;
                frame.pairX = static_cast<uint8_t>(frame.pairX + (increase ? 1 : -1));
            } else {
                const bool increase = editing::RandomSequence::NextBit() != 0;
                frame.pairY = static_cast<uint8_t>(frame.pairY + (increase ? 1 : -1));
            }
        }
    } while (frame.pairX == 0 && frame.pairY == 0);
}

/* 0x418854 to 0x41891F and 0x4188CC to 0x418917 for one pair: the walk when enabled, then the point (mapX + dx, mapY + dy),
 * its bounds, and the key path for the cell. A point off the map goes straight to the tail. */
void PlacePair(PlacementFrame &frame) {
    const bool zeroPairWithSpray = frame.stateDword != 0 && frame.pairX == 0 && frame.pairY == 0;
    if (zeroPairWithSpray) {
        return; /* 0x41AA49: the pair loop ends here; the tail runs with no pending pair */
    }
    if (WalkEnabledFlag() != 0 && frame.drawTrace == 0 && (frame.pairX != 0 || frame.pairY != 0)) {
        WalkPairUntilNonzero(frame);
    }

    const int32_t deltaX = static_cast<int8_t>(frame.pairX);
    const int32_t deltaY = static_cast<int8_t>(frame.pairY);
    const int32_t pointX = frame.mapX + deltaX;
    const int32_t pointY = frame.mapY + deltaY;
    const int32_t width = mapsupport::MapWidth();
    if (pointX < 0 || pointX >= width || pointY < 0 || pointY >= width) {
        return;
    }
    const int32_t cell = pointY * width + pointX;
    PlaceMapToolKey(frame, cell, pointX, pointY);
}

} // namespace

/* 0x4182F0 for the handled keys (see PlaceMapTool.hpp) */
int32_t CC_CDECL PlaceMapTool(int32_t mapX, int32_t mapY, int32_t toolKey, int32_t stateByteB, int32_t stateDword,
                              int32_t stateByteA, int32_t controlFlag, int32_t leftButtonFlag, int32_t shiftFlag) {
    if (!IsMapToolKey(toolKey)) {
        return 0;
    }
    PlacementFrame frame = BeginPlacement(mapX, mapY, toolKey, stateByteB, stateDword, stateByteA, controlFlag,
                                          leftButtonFlag, shiftFlag);
    do {
        ReadNextPair(frame);
        PlacePair(frame);
    } while (FinishPlacement(frame) == PlacementTailExit::ContinuePairLoop);
    return -1;
}

} // namespace placement
} // namespace editor
