/* ObjectRecordList.hpp - the editor's list of placed objects: a pointer to records (ObjectRecord, 20 bytes each), the count
 * (+4) and the capacity (+8). Only these three fields are declared: the object is larger (the constructor 0x414330 that
 * sets up the rest is not ported, so the list is created by the original code). Its other fields (+0x180C to +0x1844
 * and more) are used by unported functions and are not named here.
 *
 * Functions of the list that are ported keep the original's convention: ecx = this, ret N; a return value in eax that
 * the original leaves (an index times 20, a count) is returned too. */
#ifndef EDITOR_OBJECTS_OBJECTRECORDLIST_HPP
#define EDITOR_OBJECTS_OBJECTRECORDLIST_HPP

#include <stddef.h>
#include <stdint.h>

#include "msvc6.h"
#include "objects/ObjectFootprint.hpp"
#include "objects/ObjectRecord.hpp"

namespace editor {
namespace objects {

class ObjectRecordList {
public:
    /* 0x414390 (thiscall, no arguments; ret; returns 1 when the allocation succeeded, else 0): allocates capacity records
     * and stores the pointer. */
    bool AllocateRecords();

    /* 0x4146B0 (thiscall, one argument: the kind; ret 4; returns 1 or 0 in eax). A kind of -1 answers whether the list
     * has any record at all. */
    bool HasRecordOfKind(int32_t kind);

    /* 0x416900 (thiscall, no arguments; ret; returns 1 or 0 in eax): whether a record's variant (+4) is 80 to 82. */
    bool HasRecordVariantFrom80To82();

    /* 0x416930 (thiscall, two arguments: x, y; ret 8; returns the index of the first record at that position, or -1). */
    int32_t FindRecordIndexAt(uint32_t x, uint32_t y);

    /* 0x416980 (thiscall, no arguments; ret; the eax value is not set). Writes one word per record into the global word
     * array of ObjectGlobals.hpp at index y * MapWidth + x: (kind + 0x2F) << 8 + variant, taken as 16 bits. */
    void StampRecordCells();

    /* 0x4168B0 (thiscall, one argument: the kind; ret 4; returns the count in eax). For each record of the kind it calls
     * 0x4169E0 (x, y, 0) (not ported); a nonzero answer restarts the scan from the first record. */
    int32_t ApplyToRecordsOfKind(int32_t kind);

    /* 0x416090 (thiscall, two arguments; ret 8; returns the eax of 0x4160B0). Calls the unported 0x4160B0 with the
     * arguments (first, second, 1). Guess: a rule for one kind and one value. */
    int32_t RunKindRule(int32_t kind, int32_t value);

    /* 0x415580 (thiscall, two arguments: the footprint to fill, the index; ret 8; returns index * 20 in eax). A record
     * with placed == 0 gives the default footprint {1, 0, ...}. */
    uint32_t ReadFootprint(ObjectFootprint *footprint, int32_t index);

    /* 0x415650 (thiscall, two arguments: the footprint, the index; ret 8; returns index * 20 in eax). Sets placed to 1
     * and writes the footprint's low bytes. */
    uint32_t WriteFootprint(const ObjectFootprint *footprint, int32_t index);

    ObjectRecord *records; /* +0 */
    int32_t count;         /* +4 */
    int32_t capacity;      /* +8 records allocated (the allocation is capacity * 20 bytes) */
};

static_assert(offsetof(ObjectRecordList, records) == 0, "records at +0");
static_assert(offsetof(ObjectRecordList, count) == 4, "count at +4");
static_assert(offsetof(ObjectRecordList, capacity) == 8, "capacity at +8");

/* Hook entries (the original's convention: ecx = this, ret N). */
int32_t CC_THISCALL S4R_ObjectRecordList_AllocateRecords(ObjectRecordList *self);                                        /* 0x414390 */
int32_t CC_THISCALL S4R_ObjectRecordList_HasRecordOfKind(ObjectRecordList *self, int32_t kind);                           /* 0x4146B0 */
int32_t CC_THISCALL S4R_ObjectRecordList_HasRecordVariantFrom80To82(ObjectRecordList *self);                             /* 0x416900 */
int32_t CC_THISCALL S4R_ObjectRecordList_FindRecordIndexAt(ObjectRecordList *self, uint32_t x, uint32_t y);             /* 0x416930 */
void CC_THISCALL S4R_ObjectRecordList_StampRecordCells(ObjectRecordList *self);                                          /* 0x416980 */
int32_t CC_THISCALL S4R_ObjectRecordList_ApplyToRecordsOfKind(ObjectRecordList *self, int32_t kind);                     /* 0x4168B0 */
int32_t CC_THISCALL S4R_ObjectRecordList_RunKindRule(ObjectRecordList *self, int32_t kind, int32_t value);               /* 0x416090 */
uint32_t CC_THISCALL S4R_ObjectRecordList_ReadFootprint(ObjectRecordList *self, ObjectFootprint *footprint, int32_t index); /* 0x415580 */
uint32_t CC_THISCALL S4R_ObjectRecordList_WriteFootprint(ObjectRecordList *self, const ObjectFootprint *footprint, int32_t index); /* 0x415650 */

} // namespace objects
} // namespace editor

#endif
