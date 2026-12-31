/* PlaceOwnerMark.hpp - 0x4182F0 (cdecl, nine stack arguments, the caller pops 0x24; returns -1) for the key 0x12C (listing
 * 0x418919 to 0x41891F, 0x41A3EF to 0x41A47A). The setup and the pair loop with the shared tail run. Per cell: when the
 * ground type is 0 to 7 or 0x60 to 0x63, the owner byte becomes 8; then the control or the shift key clears the owner byte.
 * Any other key returns 0 at once and does nothing. */
#pragma once

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace placement {

int32_t CC_CDECL PlaceOwnerMark(int32_t mapX, int32_t mapY, int32_t toolKey, int32_t stateByteB, int32_t stateDword,
                                int32_t stateByteA, int32_t controlFlag, int32_t leftButtonFlag, int32_t shiftFlag);

} // namespace placement
} // namespace editor
