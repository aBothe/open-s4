/* PlacementMapToolKeys.cpp - the key paths of 0x4182F0 for the tool keys 0x12D to 0x135 and 0x190 to 0x195 (see the header).
 * Checked against the listing: the arms are at 0x41A666, 0x41A4B3, 0x41A546, 0x41A5DB, 0x41A633, 0x41A843 and 0x41A731 to
 * 0x41A781; the flag block is at 0x41A4F9 (and 0x41A58D, 0x41A619, 0x41A6E4 after the other arms). The cell byte is byte 3 of
 * the four-byte cell record (0x48DB1C), the ground byte is byte 1 of the four-byte ground record (0x48DB18). */

#include "placement/PlacementMapToolKeys.hpp"

#include <stdint.h>

#include "editing/EditingRandomSequence.hpp"
#include "objects/ObjectGlobals.hpp"
#include "Original.hpp"
#include "tools/MapObjectCells.hpp"
#include "tools/ToolEntryList6.hpp"
#include "tools/ToolEntryList8.hpp"
#include "views/MapMarks.hpp"
#include "world/WorldRecords.hpp"

namespace editor {
namespace placement {

namespace {

/* the undo tag of the cell record changes (0x417110 with 7, from every arm) */
constexpr uint32_t kCellRecordUndoTag = 7;

/* the ground byte that the kind keys accept (0x41A66C) */
constexpr uint8_t kGroundTypeAccepted = 0x20;

/* the byte that the kind keys store for their index 0 to 4 (dword table 0x41B408: 0x41A6D1 = 0x18, 0x41A6C4 = 0x48,
 * 0x41A69E = 0x38, 0x41A6AB = 0x28, 0x41A6B7 = 0x58) */
constexpr uint8_t kCellByteOfKind[5] = {0x18, 0x48, 0x38, 0x28, 0x58};

/* the first and the last of the kind keys (0x12D to 0x131 store a kind), and the key of the level keys (0x132 to 0x134) */
constexpr int32_t kFirstKindKey = 0x12D;
constexpr int32_t kLastKindKey = 0x131;
constexpr int32_t kRaiseCountKey = 0x132;
constexpr int32_t kLowerCountKey = 0x133;
constexpr int32_t kRandomCountKey = 0x134;
constexpr int32_t kClearCellKey = 0x135;
constexpr int32_t kRemoveOrAddKey = 0x190;
constexpr int32_t kFirstSetValueKey = 0x191;
constexpr int32_t kLastSetValueKey = 0x195;

/* 0x190 is the kind of the entry that the add of 0x41A8xx gets (through RecordValueOfKind with index -1); the add stores
 * the value 8 (its push) */
constexpr int32_t kRemoveOrAddKind = 0x190;
constexpr int32_t kRemoveOrAddIndex = -1;
constexpr int32_t kRemoveOrAddValue = 8;

/* 0x48DB1C: the cell record of the map, four bytes per cell; byte 3 is the byte these paths change */
inline uint8_t &CellRecordByte(int32_t cell) { return objects::CellInfoGrid()[4 * cell + 3]; }

/* 0x48DB18: the ground record of the map, four bytes per cell; byte 1 is the ground type */
inline uint8_t GroundType(int32_t cell) { return objects::GroundGrid()[4 * cell + 1]; }

/* 0x417110 (ObjectEntryLog::Append through the recorder 0x48DB0C) with the cell and the old byte, then the byte is read again
 * by the callers that store a new value */
inline void RecordCellByte(int32_t cell) {
    objects::RecordChange(static_cast<uint32_t>(cell), kCellRecordUndoTag, CellRecordByte(cell));
}

/* 0x41A6FE (and 0x41A513, 0x41A5A7, 0x41A633): records the byte, clears it and updates the cell mark (0x423E20) */
void ClearCellRecordByte(int32_t cell) {
    RecordCellByte(cell);
    CellRecordByte(cell) = 0;
    views::S4R_UpdateCellMark(cell);
}

/* the flag block (0x41A4F9, 0x41A58D, 0x41A619, 0x41A6E4): clears the cell byte when the control or the shift flag is set */
void ClearWhenFlagged(const PlacementFrame &frame, int32_t cell) {
    if (frame.controlFlag != 0 || frame.shiftFlag != 0) {
        ClearCellRecordByte(cell);
    }
}

/* 0x41A666 (keys 0x12D to 0x131): on ground 0x20, the old byte is recorded; the index of the key (0 to 4) selects the new
 * byte. An index above 4 (not reached by the dispatch) records and changes nothing more. */
void SetKindByteOnGround(int32_t cell, int32_t index) {
    if (GroundType(cell) != kGroundTypeAccepted) {
        return;
    }
    RecordCellByte(cell);
    if (index < 0 || index > 4) {
        return;
    }
    CellRecordByte(cell) = kCellByteOfKind[index];
    views::S4R_UpdateCellMark(cell);
}

/* 0x41A4B3 (key 0x132): a nonzero byte gets one more in its low nibble, up to 15; the high nibble stays */
void RaiseCellCount(int32_t cell) {
    const uint8_t value = CellRecordByte(cell);
    if (value == 0) {
        return;
    }
    RecordCellByte(cell);
    int32_t low = (value & 0xF) + 1;
    if (low > 0xF) {
        low = 0xF;
    }
    CellRecordByte(cell) = static_cast<uint8_t>((value & 0xF0) + low);
    views::S4R_UpdateCellMark(cell);
}

/* 0x41A546 (key 0x133): a nonzero byte gives one from its low nibble, not below 1 (signed compare at 0x41A56B) */
void LowerCellCount(int32_t cell) {
    const uint8_t value = CellRecordByte(cell);
    if (value == 0) {
        return;
    }
    RecordCellByte(cell);
    int32_t low = (value & 0xF) - 1;
    if (low < 1) {
        low = 1;
    }
    CellRecordByte(cell) = static_cast<uint8_t>((value & 0xF0) + low);
    views::S4R_UpdateCellMark(cell);
}

/* 0x41A5DB (key 0x134): a nonzero byte gets a random low nibble: NextBelow(15) + 1, from 1 to 15 */
void RandomizeCellCount(int32_t cell) {
    const uint8_t value = CellRecordByte(cell);
    if (value == 0) {
        return;
    }
    RecordCellByte(cell);
    const uint32_t draw = editing::RandomSequence::NextBelow(0xF);
    CellRecordByte(cell) = static_cast<uint8_t>((value & 0xF0) + draw + 1);
    views::S4R_UpdateCellMark(cell);
}

/* 0x41A843 (key 0x190): with the control or the shift flag, the tool entry at the point is removed (ToolEntryList8::Remove,
 * mode 0); with the shift flag too, the object cell (MapObjectCells::RemoveObjectAt, 0x4140C0) and the tool entry of list 6
 * (ToolEntryList6::RemoveEntry with mode 0xFF, 0x4128D0) are removed. Without the flags, an entry of the kind that
 * RecordValueOfKind gives for 0x190 is added with value 8 (ToolEntryList8::Add, 0x411BA0). */
void RemoveOrAddToolEntry(const PlacementFrame &frame, int32_t pointX, int32_t pointY) {
    if (frame.controlFlag != 0 || frame.shiftFlag != 0) {
        OriginalGlobal<tools::ToolEntryList8 *>(0x48DAFC)->Remove(pointX, pointY, 0);
        if (frame.shiftFlag != 0) {
            OriginalGlobal<tools::MapObjectCells *>(0x48DAF4)->RemoveObjectAt(pointX, pointY);
            OriginalGlobal<tools::ToolEntryList6 *>(0x48DAF8)->RemoveEntry(pointX, pointY, 0xFF);
        }
        return;
    }
    const int32_t kind = world::S4R_RecordValueOfKind(kRemoveOrAddKind, kRemoveOrAddIndex);
    OriginalGlobal<tools::ToolEntryList8 *>(0x48DAFC)->Add(pointX, pointY, kind, kRemoveOrAddValue, 0, 0);
}

} // namespace

/* 0x41A491 dispatch and its arms (see the header) */
void PlaceMapToolKey(const PlacementFrame &frame, int32_t cell, int32_t pointX, int32_t pointY) {
    const int32_t toolKey = frame.toolKey;
    if (toolKey >= kFirstKindKey && toolKey <= kLastKindKey) {
        SetKindByteOnGround(cell, toolKey - kFirstKindKey);
        ClearWhenFlagged(frame, cell);
    } else if (toolKey == kRaiseCountKey) {
        RaiseCellCount(cell);
        ClearWhenFlagged(frame, cell);
    } else if (toolKey == kLowerCountKey) {
        LowerCellCount(cell);
        ClearWhenFlagged(frame, cell);
    } else if (toolKey == kRandomCountKey) {
        RandomizeCellCount(cell);
        ClearWhenFlagged(frame, cell);
    } else if (toolKey == kClearCellKey) {
        ClearCellRecordByte(cell);
    } else if (toolKey == kRemoveOrAddKey) {
        RemoveOrAddToolEntry(frame, pointX, pointY);
    } else if (toolKey >= kFirstSetValueKey && toolKey <= kLastSetValueKey) {
        OriginalGlobal<tools::ToolEntryList8 *>(0x48DAFC)->SetValueAt(pointX, pointY, toolKey - kFirstSetValueKey);
    }
}

} // namespace placement
} // namespace editor
