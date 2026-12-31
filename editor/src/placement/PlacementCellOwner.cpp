/* PlacementCellOwner.cpp - the owner byte of a map cell as the placement keys change it (see PlacementCellOwner.hpp).
 * Listing: 0x41A404 to 0x41A42A (set to 8), 0x41A44C to 0x41A477 (cleared). */

#include "placement/PlacementCellOwner.hpp"

#include <stdint.h>

#include "objects/ObjectGlobals.hpp"
#include "views/MapMarks.hpp"

namespace editor {
namespace placement {

namespace {

/* the undo tag of an owner byte change (0x417110 with 7 in every arm) */
constexpr uint32_t kOwnerByteUndoTag = 7;

} // namespace

/* 0x417110 (tag 7, the old byte), the byte of the cell record (0x48DB1C, byte 3), then 0x423E20 (UpdateCellMark) */
void SetCellOwnerByte(int32_t cell, uint8_t value) {
    uint8_t *cellRecord = objects::CellInfoGrid() + 4 * cell;
    objects::RecordChange(static_cast<uint32_t>(cell), kOwnerByteUndoTag, cellRecord[3]);
    cellRecord[3] = value;
    views::S4R_UpdateCellMark(cell);
}

/* 0x41A432 to 0x41A447: control (argument seven) or shift (argument nine) nonzero clears the owner byte */
void ClearCellOwnerWhenFlagged(const PlacementFrame &frame, int32_t cell) {
    if (frame.controlFlag != 0 || frame.shiftFlag != 0) {
        SetCellOwnerByte(cell, 0);
    }
}

} // namespace placement
} // namespace editor
