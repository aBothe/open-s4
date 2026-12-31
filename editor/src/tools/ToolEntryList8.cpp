/* ToolEntryList8.cpp - the members of ToolEntryList8 (0x412060, 0x412090, 0x412350, 0x412380, 0x412600, 0x413150,
 * 0x4120E0, 0x412180, 0x4133E0; all thiscall). */
#include "objects/ObjectEntryLog.hpp"
#include "tools/ToolEntryList8.hpp"

#include "tools/MapObjectCells.hpp"
#include "tools/ToolGlobals.hpp"

namespace editor {
namespace tools {

namespace {

/* 0x417110 (thiscall on the undo recorder, three stack arguments key, tag, value; ret 0xC): records one change of a cell. */

constexpr uint32_t kRecordTagValueChange = 0xB;
constexpr int32_t kMaximumValue = 8;

} // namespace

/* 0x412090: the search compares the first word with x and the third word with y, both as 32-bit values. */
int32_t ToolEntryList8::FindIndex(int32_t x, int32_t y) {
    for (int32_t index = 0; index < count; ++index) {
        const ToolEntry8 &entry = entries[index];
        if (static_cast<int32_t>(entry.x) == x && static_cast<int32_t>(entry.y) == y) {
            return index;
        }
    }
    return -1;
}

/* 0x412060 */
bool ToolEntryList8::HasKindFrom26To2A() {
    for (int32_t index = 0; index < count; ++index) {
        uint8_t kind = entries[index].kind;
        if (kind >= 0x26 && kind <= 0x2A) {
            return true;
        }
    }
    return false;
}

/* 0x412350: the original leaves -1 from the search in eax when there is no record. */
int32_t ToolEntryList8::ValueAt(int32_t x, int32_t y) {
    int32_t index = FindIndex(x, y);
    if (index == -1) {
        return -1;
    }
    return entries[index].value;
}

/* 0x412380: as ValueAt, with the kind. */
int32_t ToolEntryList8::KindAt(int32_t x, int32_t y) {
    int32_t index = FindIndex(x, y);
    if (index == -1) {
        return -1;
    }
    return entries[index].kind;
}

/* 0x412600: the cell of a record is y * MapWidth + x; the cell info grid is read at 4 bytes per cell, byte 1. */
int32_t ToolEntryList8::SumValuesMatching(int32_t cellInfoByte1, int32_t entryKind) {
    int32_t width = MapWidthGlobal();
    uint8_t *cellInfo = CellInfoGlobal();
    int32_t sum = 0;
    for (int32_t index = 0; index < count; ++index) {
        const ToolEntry8 &entry = entries[index];
        if (static_cast<int32_t>(entry.kind) != entryKind) {
            continue;
        }
        int32_t cell = static_cast<int32_t>(entry.y) * width + static_cast<int32_t>(entry.x);
        if (static_cast<int32_t>(cellInfo[cell * 4 + 1]) == cellInfoByte1) {
            sum += entry.value;
        }
    }
    return sum;
}

/* 0x413150: the original's loop reads the width again on each pass; it is constant here. The count is set after the
 * loop. A count of 0 or less leaves no pass. The loop exit leaves the cell count in eax, the empty path leaves 0. */
int32_t ToolEntryList8::ClearEntries() {
    uint32_t width = static_cast<uint32_t>(MapWidthGlobal());
    int32_t cellCount = static_cast<int32_t>(width * width);
    uint8_t *flags = CellFlagsGlobal();
    for (int32_t cell = 0; cell < cellCount; ++cell) {
        flags[cell] = static_cast<uint8_t>(flags[cell] & 0xFD);
    }
    count = 0;
    return cellCount > 0 ? cellCount : 0;
}

/* 0x4133E0: the first dword of the minimap words and of the cell words is zeroed, then ClearEntries, then
 * RefreshCellGrids (virtual slot 0) of this object. The value of that call is returned: the original leaves it in eax. */
int32_t ToolEntryList8::ResetAll() {
    *static_cast<uint32_t *>(MinimapWordsGlobal()) = 0;
    *reinterpret_cast<uint32_t *>(CellWordsGlobal()) = 0;
    ClearEntries();
    return RefreshCellGrids();
}

/* 0x413260 (slot 0 of the vtable 0x445BFC, cdecl with no arguments in the original): the object cells of the whole map.
 * The original's eax is not read by any caller, so this returns 0. */
int32_t ToolEntryList8::RefreshCellGrids() {
    MapObjectCells::StampObjectCells();
    return 0;
}

/* 0x4120E0 */
int32_t ToolEntryList8::DecrementValueAt(int32_t x, int32_t y) {
    int32_t index = FindIndex(x, y);
    if (index == -1) {
        return -1;
    }
    uint8_t valueBefore = entries[index].value;
    objects::S4R_ObjectEntryLog_Append(static_cast<objects::ObjectEntryLog *>(UndoRecorderGlobal()), (static_cast<uint32_t>(y) << 16) + static_cast<uint32_t>(x),
                                             kRecordTagValueChange, valueBefore);
    int32_t lowered = static_cast<int32_t>(entries[index].value) - 1;
    int32_t newValue = lowered >= 1 ? lowered : 1;
    StoreValueAt(index, x, y, newValue);
    return newValue;
}

/* 0x412180 */
int32_t ToolEntryList8::IncrementValueAt(int32_t x, int32_t y) {
    int32_t index = FindIndex(x, y);
    if (index == -1) {
        return -1;
    }
    uint8_t valueBefore = entries[index].value;
    objects::S4R_ObjectEntryLog_Append(static_cast<objects::ObjectEntryLog *>(UndoRecorderGlobal()), (static_cast<uint32_t>(y) << 16) + static_cast<uint32_t>(x),
                                             kRecordTagValueChange, valueBefore);
    int32_t raised = static_cast<int32_t>(entries[index].value) + 1;
    int32_t newValue = raised <= kMaximumValue ? raised : kMaximumValue;
    StoreValueAt(index, x, y, newValue);
    return newValue;
}

/* Shared by 0x4120E0 and 0x412180: the new cell word is ((newValue + 0xFF) << 8) plus the old low byte and the old high
 * nibble (0xF000), stored as 16 bits; the original adds the parts in that order, so a carry is kept as it is. */
void ToolEntryList8::StoreValueAt(int32_t index, int32_t x, int32_t y, int32_t newValue) {
    uint16_t *cellWord = &CellWordsGlobal()[y * MapWidthGlobal() + x];
    uint32_t oldWord = *cellWord;
    uint32_t newWord = ((static_cast<uint32_t>(newValue) + 0xFF) << 8) + (oldWord & 0xFF) + (oldWord & 0xF000);
    *cellWord = static_cast<uint16_t>(newWord);
    entries[index].value = static_cast<uint8_t>(newValue);
}

int32_t CC_THISCALL S4R_ToolEntryList8_FindIndex(ToolEntryList8 *self, int32_t x, int32_t y) { return self->FindIndex(x, y); }

bool CC_THISCALL S4R_ToolEntryList8_HasKindFrom26To2A(ToolEntryList8 *self) { return self->HasKindFrom26To2A(); }

int32_t CC_THISCALL S4R_ToolEntryList8_ValueAt(ToolEntryList8 *self, int32_t x, int32_t y) { return self->ValueAt(x, y); }

int32_t CC_THISCALL S4R_ToolEntryList8_KindAt(ToolEntryList8 *self, int32_t x, int32_t y) { return self->KindAt(x, y); }

int32_t CC_THISCALL S4R_ToolEntryList8_SumValuesMatching(ToolEntryList8 *self, int32_t cellInfoByte1, int32_t entryKind) {
    return self->SumValuesMatching(cellInfoByte1, entryKind);
}

int32_t CC_THISCALL S4R_ToolEntryList8_ClearEntries(ToolEntryList8 *self) { return self->ClearEntries(); }

int32_t CC_THISCALL S4R_ToolEntryList8_ResetAll(ToolEntryList8 *self) { return self->ResetAll(); }

int32_t CC_THISCALL S4R_ToolEntryList8_DecrementValueAt(ToolEntryList8 *self, int32_t x, int32_t y) {
    return self->DecrementValueAt(x, y);
}

int32_t CC_THISCALL S4R_ToolEntryList8_IncrementValueAt(ToolEntryList8 *self, int32_t x, int32_t y) {
    return self->IncrementValueAt(x, y);
}

/* 0x412220: the random value is taken after the undo step (the recorder is called first in the original). */
int32_t ToolEntryList8::RandomizeValueAt(int32_t x, int32_t y) {
    int32_t index = FindIndex(x, y);
    if (index == -1) {
        return -1;
    }
    RecordUndoChange((static_cast<uint32_t>(y) << 16) + static_cast<uint32_t>(x), kRecordTagValueChange,
                     entries[index].value);
    int32_t newValue = static_cast<int32_t>(RandomBelow(8)) + 1;
    StoreValueAt(index, x, y, newValue);
    return newValue;
}

/* 0x4122B0 */
void ToolEntryList8::SetValueAt(int32_t x, int32_t y, int32_t value) {
    int32_t index = FindIndex(x, y);
    if (index == -1) {
        return;
    }
    if (entries[index].unknown6 != 0 && value == 0) {
        return;
    }
    RecordUndoChange((static_cast<uint32_t>(y) << 16) + static_cast<uint32_t>(x), kRecordTagValueChange,
                     entries[index].value);
    StoreValueAt(index, x, y, value);
}

/* 0x4123B0 */
int32_t ToolEntryList8::SetKindAt(int32_t x, int32_t y, int32_t kind) {
    int32_t index = FindIndex(x, y);
    if (index == -1) {
        return -1;
    }
    uint16_t *cellWord = &CellWordsGlobal()[y * MapWidthGlobal() + x];
    uint32_t oldWord = *cellWord;
    *cellWord = static_cast<uint16_t>((oldWord & 0xF000) + (static_cast<uint32_t>(kind) + (oldWord & 0xF00)));
    entries[index].kind = static_cast<uint8_t>(kind);
    return index;
}

int32_t CC_THISCALL S4R_ToolEntryList8_RandomizeValueAt(ToolEntryList8 *self, int32_t x, int32_t y) {
    return self->RandomizeValueAt(x, y);
}

void CC_THISCALL S4R_ToolEntryList8_SetValueAt(ToolEntryList8 *self, int32_t x, int32_t y, int32_t value) {
    self->SetValueAt(x, y, value);
}

int32_t CC_THISCALL S4R_ToolEntryList8_SetKindAt(ToolEntryList8 *self, int32_t x, int32_t y, int32_t kind) {
    return self->SetKindAt(x, y, kind);
}

/* 0x413110: the constructor. The vptr is written by the compiler. */
ToolEntryList8::ToolEntryList8() {
    count = 0;
    unknownC = 0;
    capacity = EntryListCapacityForMapCells();
}

ToolEntryList8 *CC_THISCALL S4R_ToolEntryList8_Construct(ToolEntryList8 *self) { return new (self) ToolEntryList8(); }

} // namespace tools
} // namespace editor
