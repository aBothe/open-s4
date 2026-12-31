/* PlaceGroundFlag.hpp - 0x4182F0 (cdecl, nine stack arguments, the caller pops 0x24; returns eax) for the ground flag keys
 * 0xF4 (dark land) and 0xF5 (the bit 0x20 of the ground flags): the setup (PlacementSetup.hpp), the pair loop
 * (PlacementPairLoop.hpp) with the key paths of PlacementGroundFlagKeys.hpp, and the shared tail (PlacementTail.hpp).
 * Returns -1 for these keys; any other key returns 0 at once and does nothing. */
#pragma once

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace placement {

/* arguments: as PlaceRiver.hpp */
int32_t CC_CDECL PlaceGroundFlag(int32_t mapX, int32_t mapY, int32_t toolKey, int32_t stateByteB, int32_t stateDword,
                                 int32_t stateByteA, int32_t controlFlag, int32_t leftButtonFlag, int32_t shiftFlag);

} // namespace placement
} // namespace editor
