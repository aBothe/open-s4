/* ToolEntryList6.cpp - the members of ToolEntryList6 (0x4128A0, 0x412EB0, 0x412F30; all thiscall). */
#include "tools/ToolEntryList6.hpp"

#include "tools/MapObjectCells.hpp"
#include "tools/ToolGlobals.hpp"

namespace editor {
namespace tools {

/* 0x4128A0 */
bool ToolEntryList6::HasKindFrom3DTo41() {
    for (int32_t index = 0; index < count; ++index) {
        uint8_t kind = entries[index].kind;
        if (kind >= 0x3D && kind <= 0x41) {
            return true;
        }
    }
    return false;
}

/* 0x412EB0 (slot 0 of the vtable 0x445BF8): the cell index is y * MapWidth + x, as in ToolEntryList8. The original returns
 * the count in eax. */
int32_t ToolEntryList6::WriteEntriesToCellGrids() { return WriteRecordsToCellGrids(entries, count); }

/* the loop of 0x412EB0, with the records of six bytes (see the header) */
int32_t ToolEntryList6::WriteRecordsToCellGrids(const ToolEntry6 *records, int32_t count) {
    int32_t width = MapWidthGlobal();
    uint8_t *flags = CellFlagsGlobal();
    uint16_t *cellWords = CellWordsGlobal();
    for (int32_t index = 0; index < count; ++index) {
        const ToolEntry6 &entry = records[index];
        int32_t cell = static_cast<int32_t>(entry.y) * width + static_cast<int32_t>(entry.x);
        flags[cell] = static_cast<uint8_t>(flags[cell] | 0x04);
        uint32_t cellWordValue = ((static_cast<uint32_t>(entry.value) + 0x1F) << 8) + entry.kind;
        cellWords[cell] = static_cast<uint16_t>(cellWordValue);
    }
    return count;
}

/* 0x412F30: the -1 argument asks whether there is any record at all. */
int32_t ToolEntryList6::HasValue(int32_t value) {
    if (value == -1) {
        return count > 0 ? 1 : 0;
    }
    for (int32_t index = 0; index < count; ++index) {
        if (static_cast<int32_t>(entries[index].value) == value) {
            return 1;
        }
    }
    return 0;
}

bool CC_THISCALL S4R_ToolEntryList6_HasKindFrom3DTo41(ToolEntryList6 *self) { return self->HasKindFrom3DTo41(); }

int32_t CC_THISCALL S4R_ToolEntryList6_WriteEntriesToCellGrids(ToolEntryList6 *self) { return self->WriteEntriesToCellGrids(); }

int32_t CC_THISCALL S4R_ToolEntryList6_HasValue(ToolEntryList6 *self, int32_t value) { return self->HasValue(value); }

/* 0x412670: the constructor. The original first runs the ToolEntryList8 constructor (0x413110) and then overwrites its
 * vtable, count and capacity; the bytes that remain are the same as written here (unknownC is 0 in both). */
ToolEntryList6::ToolEntryList6() {
    count = 0;
    unknownC = 0;
    capacity = EntryListCapacityForMapCells();
    entries = static_cast<ToolEntry6 *>(AllocateEntryBytes(uint32_t(capacity) * sizeof(ToolEntry6)));
}

/* 0x4126E0: the destructor body. The entries are freed; the vtable stores of the original are not needed. */
void ToolEntryList6::Release() { FreeEntryBytes(entries); }

/* 0x413260 (slot 1 of the vtable 0x445BF8): the object cells of the whole map, as for ToolEntryList8 (see there). */
int32_t ToolEntryList6::StampMapObjectCells() {
    MapObjectCells::StampObjectCells();
    return 0;
}

ToolEntryList6 *CC_THISCALL S4R_ToolEntryList6_Construct(ToolEntryList6 *self) { return new (self) ToolEntryList6(); }

void CC_THISCALL S4R_ToolEntryList6_Release(ToolEntryList6 *self) { self->Release(); }

} // namespace tools
} // namespace editor
