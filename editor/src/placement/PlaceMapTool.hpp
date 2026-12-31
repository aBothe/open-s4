/* PlaceMapTool.hpp - 0x4182F0 (cdecl, nine stack arguments, the caller pops 0x24; returns eax) for the tool keys 0x12D to
 * 0x135 and 0x190 to 0x195: the setup (PlacementSetup.hpp), the pair loop that runs the key path for each (dx, dy) pair of
 * the stroke (0x41881F to 0x418917), and the shared tail (PlacementTail.hpp). Every path returns -1.
 * Keys outside those ranges are not handled: the function returns 0 at once and does nothing. */
#pragma once

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace placement {

/* arguments: mapX (1), mapY (2), toolKey (3), stateByteB, the brush radius (4), stateDword (5: a spray or walk flag),
 * stateByteA, the footprint count (6), controlFlag (7), leftButtonFlag (8: 1 for a button down, 0 for a move) and shiftFlag (9) */
int32_t CC_CDECL PlaceMapTool(int32_t mapX, int32_t mapY, int32_t toolKey, int32_t stateByteB, int32_t stateDword,
                              int32_t stateByteA, int32_t controlFlag, int32_t leftButtonFlag, int32_t shiftFlag);

} // namespace placement
} // namespace editor
