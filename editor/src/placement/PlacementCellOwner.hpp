/* PlacementCellOwner.hpp - the owner byte of a map cell (byte 3 of the cell record at 0x48DB1C) as the placement keys change
 * it. Both helpers record the change for the undo log (ObjectEntryLog::Append with the tag 7, the old byte) before they
 * change the byte, and then update the cell's mark (UpdateCellMark, 0x423E20); the same steps as in PlacementMapToolKeys.cpp
 * (ClearCellRecordByte, 0x41A6FE). */
#pragma once

#include <stdint.h>

#include "placement/PlacementFrame.hpp"

namespace editor {
namespace placement {

/* records the old owner byte, sets the byte to value, and updates the cell mark (0x41A3FE and 0x41A44C use it) */
void SetCellOwnerByte(int32_t cell, uint8_t value);

/* the clear of the owner byte that the control or the shift key asks for (0x41A432 to 0x41A477): with either flag set,
 * SetCellOwnerByte(cell, 0); otherwise nothing */
void ClearCellOwnerWhenFlagged(const PlacementFrame &frame, int32_t cell);

} // namespace placement
} // namespace editor
