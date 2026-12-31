/* PlaceOwnerMark.cpp - 0x4182F0 for the key 0x12C (see PlaceOwnerMark.hpp). The key path is the arm at 0x41A3EF. */

#include "placement/PlaceOwnerMark.hpp"

#include <stdint.h>

#include "Original.hpp"
#include "objects/ObjectGlobals.hpp"
#include "placement/PlacementCellOwner.hpp"
#include "placement/PlacementFrame.hpp"
#include "placement/PlacementPairLoop.hpp"
#include "placement/PlacementSetup.hpp"

namespace editor {
namespace placement {

namespace {

constexpr int32_t kOwnerMarkKey = 0x12C;

/* the owner value that a cell of a listed ground type gets (0x41A404: push 8 into byte 3) */
constexpr uint8_t kOwnerMarkValue = 8;

/* the ground types of 0x41A3F8 to 0x41A402: 0 to 7, and 0x60 to 0x63 */
bool IsMarkedGround(uint8_t groundType) {
    return groundType <= 7 || (groundType >= 0x60 && groundType <= 0x63);
}

/* 0x41A3EF to 0x41A47A for one point of the pair loop */
void OwnerMarkKey(PlacementFrame &frame, int32_t cell, int32_t pointX, int32_t pointY) {
    (void)pointX;
    (void)pointY;
    const uint8_t groundType = objects::GroundGrid()[4 * cell + 1];
    if (IsMarkedGround(groundType)) {
        SetCellOwnerByte(cell, kOwnerMarkValue);
    }
    ClearCellOwnerWhenFlagged(frame, cell);
}

} // namespace

/* 0x4182F0 for the key 0x12C (see PlaceOwnerMark.hpp) */
int32_t CC_CDECL PlaceOwnerMark(int32_t mapX, int32_t mapY, int32_t toolKey, int32_t stateByteB, int32_t stateDword,
                                int32_t stateByteA, int32_t controlFlag, int32_t leftButtonFlag, int32_t shiftFlag) {
    if (toolKey != kOwnerMarkKey) {
        return 0;
    }
    PlacementFrame frame = BeginPlacement(mapX, mapY, toolKey, stateByteB, stateDword, stateByteA, controlFlag,
                                          leftButtonFlag, shiftFlag);
    RunPairLoop(frame, OwnerMarkKey);
    return -1;
}

} // namespace placement
} // namespace editor
