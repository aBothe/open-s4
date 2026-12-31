/* PlaceRiver.hpp - 0x4182F0 (cdecl, nine stack arguments, the caller pops 0x24; returns eax) for the river keys 0xD3 to
 * 0xD6 (ground types 0x60 to 0x63): the setup (PlacementSetup.hpp), the pair loop (PlacementPairLoop.hpp) with the key path
 * of PlacementRiverKeys.hpp, and the shared tail (PlacementTail.hpp). Returns -1 for these keys; any other key returns 0
 * at once and does nothing (the caller must not pass one). */
#pragma once

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace placement {

/* arguments: mapX (1), mapY (2), toolKey (3), stateByteB (4, the brush radius; the keys use radius 1), stateDword (5),
 * stateByteA (6, the footprint count), controlFlag (7, not read here), leftButtonFlag (8) and shiftFlag (9, not read) */
int32_t CC_CDECL PlaceRiver(int32_t mapX, int32_t mapY, int32_t toolKey, int32_t stateByteB, int32_t stateDword,
                            int32_t stateByteA, int32_t controlFlag, int32_t leftButtonFlag, int32_t shiftFlag);

} // namespace placement
} // namespace editor
