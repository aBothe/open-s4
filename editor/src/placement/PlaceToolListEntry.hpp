/* PlaceToolListEntry.hpp - 0x4182F0 (cdecl, nine stack arguments, the caller pops 0x24; returns -1) for the keys 0x196 and
 * 0x1A1, with the setup, the pair loop and the shared tail:
 *   0x196 (0x41A795): ToolEntryList8::SetValueAt at the point with the value 5 (list at 0x48DAFC).
 *   0x1A1 (0x41A843 to 0x41A8C2, 0x41A885): ToolEntryList8::Remove at the point (force 0); with the shift flag too, the object
 *                     cell (MapObjectCells::RemoveObjectAt, 0x48DAF4) and the entry of list 6 (RemoveEntry with mode 0xFF,
 *                     0x48DAF8) are removed. The control flag is not read: the key 0x1A1 always takes this path.
 * Any other key returns 0 at once and does nothing. */
#pragma once

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace placement {

int32_t CC_CDECL PlaceToolListEntry(int32_t mapX, int32_t mapY, int32_t toolKey, int32_t stateByteB, int32_t stateDword,
                                    int32_t stateByteA, int32_t controlFlag, int32_t leftButtonFlag, int32_t shiftFlag);

} // namespace placement
} // namespace editor
