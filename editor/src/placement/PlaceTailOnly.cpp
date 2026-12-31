/* PlaceTailOnly.cpp - 0x4182F0 for the keys whose switch arm is the shared tail (see PlaceTailOnly.hpp). */

#include "placement/PlaceTailOnly.hpp"

#include <stdint.h>

#include "placement/PlacementFrame.hpp"
#include "placement/PlacementPairLoop.hpp"
#include "placement/PlacementSetup.hpp"

namespace editor {
namespace placement {

namespace {

constexpr int32_t kFirstTailOnlyKey = 0xD9;
constexpr int32_t kSecondTailOnlyKey = 0xE2;
constexpr int32_t kThirdTailOnlyKey = 0xE9;

bool IsTailOnlyKey(int32_t toolKey) {
    return toolKey == kFirstTailOnlyKey || toolKey == kSecondTailOnlyKey || toolKey == kThirdTailOnlyKey;
}

/* the key path: nothing (the switch arm of the listing jumps to 0x41AA2C) */
void NoKeyChange(PlacementFrame &frame, int32_t cell, int32_t pointX, int32_t pointY) {
    (void)frame;
    (void)cell;
    (void)pointX;
    (void)pointY;
}

} // namespace

/* 0x4182F0 for the tail-only keys (see PlaceTailOnly.hpp) */
int32_t CC_CDECL PlaceTailOnly(int32_t mapX, int32_t mapY, int32_t toolKey, int32_t stateByteB, int32_t stateDword,
                               int32_t stateByteA, int32_t controlFlag, int32_t leftButtonFlag, int32_t shiftFlag) {
    if (!IsTailOnlyKey(toolKey)) {
        return 0;
    }
    PlacementFrame frame = BeginPlacement(mapX, mapY, toolKey, stateByteB, stateDword, stateByteA, controlFlag,
                                          leftButtonFlag, shiftFlag);
    RunPairLoop(frame, NoKeyChange);
    return -1;
}

} // namespace placement
} // namespace editor
