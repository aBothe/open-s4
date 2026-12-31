/* PlaceNeighbourHeight.cpp - 0x4182F0 for the neighbour height keys 0xE3 to 0xE8 (see PlaceNeighbourHeight.hpp). */

#include "placement/PlaceNeighbourHeight.hpp"

#include <stdint.h>

#include "placement/PlacementFrame.hpp"
#include "placement/PlacementNeighbourHeightKeys.hpp"
#include "placement/PlacementPairLoop.hpp"
#include "placement/PlacementSetup.hpp"

namespace editor {
namespace placement {

namespace {

/* the keys of this group: switch A indices 0x1A to 0x1F */
bool IsNeighbourHeightKey(int32_t toolKey) {
    return toolKey >= 0xE3 && toolKey <= 0xE8;
}

} // namespace

/* 0x4182F0 for the neighbour height keys (see PlaceNeighbourHeight.hpp) */
int32_t CC_CDECL PlaceNeighbourHeight(int32_t mapX, int32_t mapY, int32_t toolKey, int32_t stateByteB, int32_t stateDword,
                                      int32_t stateByteA, int32_t controlFlag, int32_t leftButtonFlag, int32_t shiftFlag) {
    if (!IsNeighbourHeightKey(toolKey)) {
        return 0;
    }
    PlacementFrame frame = BeginPlacement(mapX, mapY, toolKey, stateByteB, stateDword, stateByteA, controlFlag,
                                          leftButtonFlag, shiftFlag);
    RunPairLoop(frame, PlaceNeighbourHeightKey);
    return -1;
}

} // namespace placement
} // namespace editor
