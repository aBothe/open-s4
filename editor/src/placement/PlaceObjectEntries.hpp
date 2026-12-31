/* PlaceObjectEntries.hpp - 0x4182F0 (cdecl, nine stack arguments, the caller pops 0x24; returns -1) for the keys 0x1F5,
 * 0x1F6, 0x2710, 0x3E8 and 0x3ED, with the setup, the pair loop and the shared tail (listing 0x41A8C7 to 0x41AA2C):
 *   0x1F5, 0x1F6 (0x41A8FA): with the control or the shift flag (or key 0x1F6) the object of the point is removed
 *                 (MapObjectCells::RemoveObjectAt, 0x48DAF4), and with the shift flag also the entries of lists 6 and 8;
 *                 otherwise the object of the key's kind is added there (RecordValueOfKind, then AddObject with testOnly 0).
 *   0x2710 (0x41A9F6): the object, the list 6 entry (mode 0xFF) and the list 8 entry (force 0) of the point are removed.
 *   0x3E8, 0x3ED (0x41A959): with the control or shift flag (or key 0x3ED) list 6 loses its entry at the point (mode 0), and
 *                 the shift flag also removes the object and the entries as 0x2710 does. Otherwise the kind's value (RecordValueOfKind)
 *                 is added to list 6 with the chosen player (0x46C8D4) when the value's table class allows it, or when the cell's
 *                 byte 1 equals the chosen player (0x41A99F); otherwise nothing.
 * Any other key returns 0 at once and does nothing. */
#pragma once

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace placement {

int32_t CC_CDECL PlaceObjectEntries(int32_t mapX, int32_t mapY, int32_t toolKey, int32_t stateByteB, int32_t stateDword,
                                    int32_t stateByteA, int32_t controlFlag, int32_t leftButtonFlag, int32_t shiftFlag);

} // namespace placement
} // namespace editor
