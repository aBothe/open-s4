/* PlaceGround.cpp - 0x4182F0 for the ground keys of the first group (see PlaceGround.hpp). */

#include "placement/PlaceGround.hpp"

#include <stdint.h>

#include "placement/PlacementFrame.hpp"
#include "placement/PlacementGroundKeys.hpp"
#include "placement/PlacementPairLoop.hpp"
#include "placement/PlacementSetup.hpp"

namespace editor {
namespace placement {

namespace {

/* the keys of this group: 0xC9 to 0xD2, 0xD8 and 0xDA to 0xE1 (switch A at 0x418942, indices 0 to 9, 0xF and 0x11 to 0x18) */
bool IsGroundKey(int32_t toolKey) {
    return (toolKey >= 0xC9 && toolKey <= 0xD2) || toolKey == 0xD8 || (toolKey >= 0xDA && toolKey <= 0xE1);
}

} // namespace

/* 0x4182F0 for the ground keys (see PlaceGround.hpp) */
int32_t CC_CDECL PlaceGround(int32_t mapX, int32_t mapY, int32_t toolKey, int32_t stateByteB, int32_t stateDword,
                             int32_t stateByteA, int32_t controlFlag, int32_t leftButtonFlag, int32_t shiftFlag) {
    if (!IsGroundKey(toolKey)) {
        return 0;
    }
    PlacementFrame frame = BeginPlacement(mapX, mapY, toolKey, stateByteB, stateDword, stateByteA, controlFlag,
                                          leftButtonFlag, shiftFlag);
    RunPairLoop(frame, PlaceGroundKey);
    return -1;
}

} // namespace placement
} // namespace editor
