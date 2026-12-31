/* PlaceDirectKeys.hpp - 0x4182F0 (cdecl, nine stack arguments, the caller pops 0x24; returns eax) for the two keys that end
 * right after the setup, without the pair loop and without the shared tail:
 *   0xD7 (0x418807): ClearLineToNearestMarkedCell at the map position (cdecl, two arguments); returns -1.
 *   0xF6 (0x41879E): the party start of the random map setup. Inside the margin of 10 cells from each edge the position is
 *                    stored for the chosen player (RandomMapSetup::SetSlotSecondValue and SetSlotThirdValue, the slot is
 *                    the chosen player 0x46C8D4), then StampSlotsIntoMinimap (0x4245B0); outside the margin nothing happens.
 *                    Returns -1 in both cases.
 * Any other key returns 0 at once and does nothing. The setup (BeginPlacement) runs for both keys first. */
#pragma once

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace placement {

int32_t CC_CDECL PlaceDirectKeys(int32_t mapX, int32_t mapY, int32_t toolKey, int32_t stateByteB, int32_t stateDword,
                                 int32_t stateByteA, int32_t controlFlag, int32_t leftButtonFlag, int32_t shiftFlag);

} // namespace placement
} // namespace editor
