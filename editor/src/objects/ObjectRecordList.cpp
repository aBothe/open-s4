/* ObjectRecordList.cpp - ported functions of the object list (see ObjectRecordList.hpp for addresses and conventions). */
#include "objects/ObjectRecordList.hpp"

#include "Original.hpp"
#include "mapsupport/MapSupportGlobals.hpp"
#include "objects/ObjectGlobals.hpp"
#include "objects/ObjectKinds.hpp"

namespace editor {
namespace objects {

namespace {

/* Unported: 0x444568 is the allocator (cdecl, one argument: the size in bytes, returns the block or 0). */
void *AllocateBytes(uint32_t byteCount) { return Original<void *(__cdecl *)(uint32_t)>(0x444568)(byteCount); }

/* Unported: 0x4169E0 (thiscall, three arguments: x, y, flag; ret 0xC). */
int32_t RemoveOrCheckRecordAt(ObjectRecordList *list, uint32_t x, uint32_t y, int32_t flag) {
    return Original<int32_t (CC_THISCALL *)(void *, int32_t, int32_t, int32_t)>(0x4169E0)(list, x, y, flag);
}

} // namespace

/* 0x414390 (thiscall, no arguments; ret; eax = 1 when the allocation is not null). Size: capacity * 20. */
bool ObjectRecordList::AllocateRecords() {
    records = static_cast<ObjectRecord *>(AllocateBytes(static_cast<uint32_t>(capacity) * sizeof(ObjectRecord)));
    return records != nullptr;
}

/* 0x4146B0 (thiscall, one argument; ret 4). A kind of -1 tests only whether there is a record (signed count > 0). */
bool ObjectRecordList::HasRecordOfKind(int32_t kind) {
    if (kind == -1) {
        return count > 0;
    }
    for (int32_t index = 0; index < count; ++index) {
        if (static_cast<int32_t>(records[index].kind) == kind) {
            return true;
        }
    }
    return false;
}

/* 0x416900 (thiscall, no arguments; ret). Tests the variant byte (+4) against 0x50 to 0x52 (unsigned). */
bool ObjectRecordList::HasRecordVariantFrom80To82() {
    for (int32_t index = 0; index < count; ++index) {
        uint8_t variant = records[index].variant;
        if (variant >= 0x50 && variant <= 0x52) {
            return true;
        }
    }
    return false;
}

/* 0x416930 (thiscall, two arguments; ret 8). The first match wins; the count is read once, as the original does. */
int32_t ObjectRecordList::FindRecordIndexAt(uint32_t x, uint32_t y) {
    for (int32_t index = 0; index < count; ++index) {
        const ObjectRecord &record = records[index];
        if (static_cast<uint32_t>(record.x) == x && static_cast<uint32_t>(record.y) == y) {
            return index;
        }
    }
    return -1;
}

/* 0x416980 (thiscall, no arguments; ret). The original multiplies the row by the map width as a 32-bit value and stores
 * the low 16 bits of ((kind + 0x2F) << 8) + variant. */
void ObjectRecordList::StampRecordCells() {
    int32_t mapWidth = editor::mapsupport::MapWidth();
    uint16_t *cellWords = RecordStampWords();
    for (int32_t index = 0; index < count; ++index) {
        const ObjectRecord &record = records[index];
        uint32_t cellValue = ((static_cast<uint32_t>(record.kind) + 0x2F) << 8) + record.variant;
        uint32_t cellIndex = static_cast<uint32_t>(record.y) * static_cast<uint32_t>(mapWidth) + record.x;
        cellWords[cellIndex] = static_cast<uint16_t>(cellValue);
    }
}

/* 0x4168B0 (thiscall, one argument; ret 4). The original reads the count again after each call; a nonzero answer of
 * 0x4169E0 starts the scan from the first record. The count is returned in eax. */
int32_t ObjectRecordList::ApplyToRecordsOfKind(int32_t kind) {
    int32_t index = 0;
    while (index < count) {
        const ObjectRecord &record = records[index];
        if (static_cast<int32_t>(record.kind) == kind &&
            RemoveOrCheckRecordAt(this, record.x, record.y, 0) != 0) {
            index = 0;
            continue;
        }
        ++index;
    }
    return count;
}

/* 0x416090 (thiscall, two arguments; ret 8): forwards (first, second, 1) to 0x4160B0 (unported, ret 0xC). */
int32_t ObjectRecordList::RunKindRule(int32_t kind, int32_t value) {
    return Original<int32_t (CC_THISCALL *)(void *, int32_t, int32_t, int32_t)>(0x4160B0)(this, kind, value, 1);
}

/* 0x415580 (thiscall, two arguments; ret 8). The eax value is index * 20 in the original, and it is returned here. */
uint32_t ObjectRecordList::ReadFootprint(ObjectFootprint *footprint, int32_t index) {
    const ObjectRecord &record = records[index];
    if (record.placed == 0) {
        footprint->SetDefault();
    } else {
        footprint->LoadBytes(record.footprint);
    }
    return static_cast<uint32_t>(index) * sizeof(ObjectRecord);
}

/* 0x415650 (thiscall, two arguments; ret 8). The original sets placed first, then the bytes. */
uint32_t ObjectRecordList::WriteFootprint(const ObjectFootprint *footprint, int32_t index) {
    ObjectRecord &record = records[index];
    record.placed = 1;
    footprint->StoreBytes(record.footprint);
    return static_cast<uint32_t>(index) * sizeof(ObjectRecord);
}

/* 0x4143C0 (thiscall, two arguments; ret 8). The original copies count * 20 bytes to the buffer, passes the byte count
 * (and the buffer and the count) to 0x410F10 with the constants 8 and 0, and writes the number of bytes that it returns
 * with WriteFile (no overlapped structure). On a failed write it closes the handle and returns 0. */
int32_t ObjectRecordList::WriteRecords(void *buffer, void *file) {
    uint32_t byteCount = static_cast<uint32_t>(count) * sizeof(ObjectRecord);
    memcpy(buffer, records, byteCount);
    uint32_t writeByteCount = Original<uint32_t (CC_CDECL *)(int32_t, int32_t, uint32_t, void *, int32_t)>(0x410F10)(
        8, 0, byteCount, buffer, count);
    DWORD writtenByteCount = 0;
    if (!WriteFile(static_cast<HANDLE>(file), buffer, writeByteCount, &writtenByteCount, nullptr)) {
        CloseHandle(static_cast<HANDLE>(file));
        return 0;
    }
    return 1;
}

/* 0x4145B0 (thiscall, no arguments; ret). The branch on the added flag copies the staged record to the end of the list
 * (saving the index first) and stamps its cell, or copies the staged slot from the saved index, moves the last record
 * into the saved index and clears the cell. The flag is toggled last. */
void ObjectRecordList::CommitOrRemoveStagedRecord() {
    if (enabled == 0) {
        return;
    }
    if (stagedAdded != 0) {
        savedIndex = static_cast<uint32_t>(count);
        records[count] = staged;
        count += 1;
        uint32_t cellValue = ((static_cast<uint32_t>(staged.kind) + 0x2F) << 8) + staged.variant;
        uint32_t cellIndex = static_cast<uint32_t>(staged.y) * static_cast<uint32_t>(editor::mapsupport::MapWidth()) + staged.x;
        RecordStampWords()[cellIndex] = static_cast<uint16_t>(cellValue);
    } else {
        staged = records[savedIndex];
        uint32_t cellIndex = static_cast<uint32_t>(staged.y) * static_cast<uint32_t>(editor::mapsupport::MapWidth()) + staged.x;
        RecordStampWords()[cellIndex] = 0;
        count -= 1;
        records[savedIndex] = records[count];
    }
    stagedAdded = (stagedAdded == 0) ? 1 : 0;
}

/* 0x4170C0 (thiscall, no arguments; ret; the old pointer is returned in eax). Guess: the list gives up its records. */
ObjectRecord *ObjectRecordList::TakeRecords() {
    ObjectRecord *taken = records;
    records = nullptr;
    return taken;
}

/* 0x415C80 (thiscall, no arguments; ret). */
void ObjectRecordList::ClearCounter180C() { counter180C = 0; }

int32_t CC_THISCALL S4R_ObjectRecordList_AllocateRecords(ObjectRecordList *self) { return self->AllocateRecords() ? 1 : 0; }

int32_t CC_THISCALL S4R_ObjectRecordList_HasRecordOfKind(ObjectRecordList *self, int32_t kind) {
    return self->HasRecordOfKind(kind) ? 1 : 0;
}

int32_t CC_THISCALL S4R_ObjectRecordList_HasRecordVariantFrom80To82(ObjectRecordList *self) {
    return self->HasRecordVariantFrom80To82() ? 1 : 0;
}

int32_t CC_THISCALL S4R_ObjectRecordList_FindRecordIndexAt(ObjectRecordList *self, uint32_t x, uint32_t y) {
    return self->FindRecordIndexAt(x, y);
}

void CC_THISCALL S4R_ObjectRecordList_StampRecordCells(ObjectRecordList *self) { self->StampRecordCells(); }

int32_t CC_THISCALL S4R_ObjectRecordList_ApplyToRecordsOfKind(ObjectRecordList *self, int32_t kind) {
    return self->ApplyToRecordsOfKind(kind);
}

int32_t CC_THISCALL S4R_ObjectRecordList_RunKindRule(ObjectRecordList *self, int32_t kind, int32_t value) {
    return self->RunKindRule(kind, value);
}

uint32_t CC_THISCALL S4R_ObjectRecordList_ReadFootprint(ObjectRecordList *self, ObjectFootprint *footprint, int32_t index) {
    return self->ReadFootprint(footprint, index);
}

uint32_t CC_THISCALL S4R_ObjectRecordList_WriteFootprint(ObjectRecordList *self, const ObjectFootprint *footprint, int32_t index) {
    return self->WriteFootprint(footprint, index);
}

int32_t CC_THISCALL S4R_ObjectRecordList_WriteRecords(ObjectRecordList *self, void *buffer, void *file) {
    return self->WriteRecords(buffer, file);
}

void CC_THISCALL S4R_ObjectRecordList_CommitOrRemoveStagedRecord(ObjectRecordList *self) { self->CommitOrRemoveStagedRecord(); }

ObjectRecord *CC_THISCALL S4R_ObjectRecordList_TakeRecords(ObjectRecordList *self) { return self->TakeRecords(); }

void CC_THISCALL S4R_ObjectRecordList_ClearCounter180C(ObjectRecordList *self) { self->ClearCounter180C(); }

} // namespace objects
} // namespace editor
