/* PlaceGroundFlag.cpp - 0x4182F0 for the ground flag keys 0xF4 and 0xF5 (see PlaceGroundFlag.hpp). */

#include "placement/PlaceGroundFlag.hpp"

#include <stdint.h>

#include "placement/PlacementFrame.hpp"
#include "placement/PlacementGroundFlagKeys.hpp"
#include "placement/PlacementPairLoop.hpp"
#include "placement/PlacementSetup.hpp"

namespace editor {
namespace placement {

namespace {

constexpr int32_t kDarkLandKey = 0xF4;
constexpr int32_t kFlagBitKey = 0xF5;

bool IsGroundFlagKey(int32_t toolKey) {
    return toolKey == kDarkLandKey || toolKey == kFlagBitKey;
}

/* the key path of the key in the frame (the pair loop calls it once per point) */
void GroundFlagKey(PlacementFrame &frame, int32_t cell, int32_t pointX, int32_t pointY) {
    if (frame.toolKey == kDarkLandKey) {
        PlaceDarkLandKey(frame, cell, pointX, pointY);
    } else {
        PlaceFlagBitKey(frame, cell, pointX, pointY);
    }
}

} // namespace

/* 0x4182F0 for the ground flag keys (see PlaceGroundFlag.hpp) */
int32_t CC_CDECL PlaceGroundFlag(int32_t mapX, int32_t mapY, int32_t toolKey, int32_t stateByteB, int32_t stateDword,
                                 int32_t stateByteA, int32_t controlFlag, int32_t leftButtonFlag, int32_t shiftFlag) {
    if (!IsGroundFlagKey(toolKey)) {
        return 0;
    }
    PlacementFrame frame = BeginPlacement(mapX, mapY, toolKey, stateByteB, stateDword, stateByteA, controlFlag,
                                          leftButtonFlag, shiftFlag);
    RunPairLoop(frame, GroundFlagKey);
    return -1;
}

} // namespace placement
} // namespace editor
