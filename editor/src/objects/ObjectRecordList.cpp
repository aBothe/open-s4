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

} // namespace objects
} // namespace editor
