/* PlacementPairLoop.cpp - the pair loop of 0x4182F0 shared by the key groups (see PlacementPairLoop.hpp). Same code as
 * PlaceMapTool.cpp. */

#include "placement/PlacementPairLoop.hpp"

#include <stdint.h>

#include "Original.hpp"
#include "editing/EditingRandomSequence.hpp"
#include "mapsupport/MapSupportGlobals.hpp"
#include "placement/PlacementTail.hpp"
#include "placement/PlacementTailExit.hpp"

namespace editor {
namespace placement {

namespace {

/* 0x46C8E0: a flag that enables the random walk of a stroke's pairs (0x418854; nonzero enables) */
inline int32_t &WalkEnabledFlag() { return OriginalGlobal<int32_t>(0x46C8E0); }

/* 0x41882A to 0x418842: reads the next (dx, dy) pair from the pair pointer and advances it */
void ReadNextPair(PlacementFrame &frame) {
    const uint8_t rawX = frame.pairPointer[0];
    const uint8_t rawY = frame.pairPointer[1];
    frame.pairPointer += 2;
    frame.pairX = rawX;
    frame.pairY = rawY;
}

/* 0x41886E to 0x4188C4: the random walk of the pair (see PlaceMapTool.cpp) */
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

/* 0x418854 to 0x41891F and 0x4188CC to 0x418917 for one pair (see PlaceMapTool.cpp) */
void PlacePair(PlacementFrame &frame, PointKeyPath keyPath) {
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
    keyPath(frame, pointY * width + pointX, pointX, pointY);
}

} // namespace

/* the do-while of 0x41881F to 0x41AA43 (see the header) */
void RunPairLoop(PlacementFrame &frame, PointKeyPath keyPath) {
    do {
        ReadNextPair(frame);
        PlacePair(frame, keyPath);
    } while (FinishPlacement(frame) == PlacementTailExit::ContinuePairLoop);
}

} // namespace placement
} // namespace editor
