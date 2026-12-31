/* PlaceWeighted.cpp - 0x4182F0 for the weighted keys 0xF7 to 0xFE (see PlaceWeighted.hpp). */

#include "placement/PlaceWeighted.hpp"

#include <stdint.h>

#include "placement/PlacementFrame.hpp"
#include "placement/PlacementPairLoop.hpp"
#include "placement/PlacementSetup.hpp"
#include "placement/PlacementWeightedKeys.hpp"

namespace editor {
namespace placement {

namespace {

/* the keys of this group: switch A indices 0x2E to 0x35 */
bool IsWeightedKey(int32_t toolKey) {
    return toolKey >= 0xF7 && toolKey <= 0xFE;
}

} // namespace

/* 0x4182F0 for the weighted keys (see PlaceWeighted.hpp) */
int32_t CC_CDECL PlaceWeighted(int32_t mapX, int32_t mapY, int32_t toolKey, int32_t stateByteB, int32_t stateDword,
                               int32_t stateByteA, int32_t controlFlag, int32_t leftButtonFlag, int32_t shiftFlag) {
    if (!IsWeightedKey(toolKey)) {
        return 0;
    }
    PlacementFrame frame = BeginPlacement(mapX, mapY, toolKey, stateByteB, stateDword, stateByteA, controlFlag,
                                          leftButtonFlag, shiftFlag);
    RunPairLoop(frame, PlaceWeightedKey);
    return -1;
}

} // namespace placement
} // namespace editor
