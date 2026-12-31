/* PlaceTailOnly.hpp - 0x4182F0 (cdecl, nine stack arguments, the caller pops 0x24; returns -1) for the keys whose switch arm
 * is the shared tail 0x41AA2C itself: 0xD9 (switch A entry k = 0x10), 0xE2 (k = 0x19) and 0xE9 (k = 0x20), from the byte table
 * 0x41ADE8 and the dword table 0x41AD90 (see the tables of the port plan). The setup and the pair loop run as for every key;
 * the key path changes nothing, so each point only goes through the tail. The same holds for the key 0 (the records with no
 * key) and for every other key that no arm of the switch lists: the original's default jumps to 0x41AA2C. */
#pragma once

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace placement {

int32_t CC_CDECL PlaceTailOnly(int32_t mapX, int32_t mapY, int32_t toolKey, int32_t stateByteB, int32_t stateDword,
                               int32_t stateByteA, int32_t controlFlag, int32_t leftButtonFlag, int32_t shiftFlag);

} // namespace placement
} // namespace editor
