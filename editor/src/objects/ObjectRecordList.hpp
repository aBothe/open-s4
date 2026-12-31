/* ObjectRecordList.hpp - the editor's list of placed objects: a pointer to records (ObjectRecord, 20 bytes each), the count
 * (+4) and the capacity (+8). The object is larger (the constructor 0x414330 that sets up the rest is not ported, so the
 * list is created by the original code). The fields from +0x180C to +0x1844 are named where the ported functions use them;
 * the rest is padding.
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

    /* 0x4143C0 (thiscall, two arguments: the buffer, the file handle; ret 8; returns 1 or 0 in eax). Copies count records
     * into the buffer, lets the unported 0x410F10 (cdecl, five arguments: 8, 0, the byte count, the buffer, the count)
     * return the number of bytes to write, and writes them with WriteFile. On a failed write the handle is closed. */
    int32_t WriteRecords(void *buffer, void *file);

    /* 0x4145B0 (thiscall, no arguments; ret). Does nothing while enabled (+0x1844) is zero. Otherwise, if the staged
     * record is added (+0x1840 nonzero), it appends the staged record, takes it out and stamps its cell with the
     * value of StampRecordCells. If it is not added, it removes the record at the saved index (the last record fills
     * the hole) and clears that cell. Then it toggles the added flag. Guess: the staged record is a pending edit. */
    void CommitOrRemoveStagedRecord();

    /* 0x4170C0 (thiscall, no arguments; ret; returns the old records pointer in eax and sets it to 0). Guess: the list
     * hands out its records and forgets them. */
    ObjectRecord *TakeRecords();

    /* 0x415C80 (thiscall, no arguments; ret). Sets the counter at +0x180C to 0. Guess: a count of a second list. */
    void ClearCounter180C();

    ObjectRecord *records;        /* +0 */
    int32_t count;                /* +4 */
    int32_t capacity;             /* +8 records allocated (the allocation is capacity * 20 bytes) */
    uint8_t unknown0C[0x180C - 12]; /* +0xC to +0x180B: not named (used by unported functions) */
    uint32_t counter180C;         /* +0x180C, cleared by ClearCounter180C */
    uint32_t unknown1810;         /* +0x1810 (not read by the ported functions) */
    uint32_t unknown1814;         /* +0x1814 (not read by the ported functions) */
    uint8_t unknown1818[0x1824 - 0x1818]; /* +0x1818 to +0x1823 */
    uint32_t unknown1824;         /* +0x1824 (set by the unported constructor) */
    ObjectRecord staged;          /* +0x1828 the staged record, a copy of a record (20 bytes) */
    uint32_t savedIndex;          /* +0x183C index of the record that the staged one replaces (guess) */
    uint32_t stagedAdded;         /* +0x1840 1 when the staged record is in the list (guess: a toggle) */
    uint32_t enabled;             /* +0x1844 zero: CommitOrRemoveStagedRecord does nothing */
};

static_assert(offsetof(ObjectRecordList, records) == 0, "records at +0");
static_assert(offsetof(ObjectRecordList, count) == 4, "count at +4");
static_assert(offsetof(ObjectRecordList, capacity) == 8, "capacity at +8");
static_assert(offsetof(ObjectRecordList, counter180C) == 0x180C, "counter at +0x180C");
static_assert(offsetof(ObjectRecordList, unknown1824) == 0x1824, "field at +0x1824");
static_assert(offsetof(ObjectRecordList, staged) == 0x1828, "staged record at +0x1828");
static_assert(offsetof(ObjectRecordList, savedIndex) == 0x183C, "saved index at +0x183C");
static_assert(offsetof(ObjectRecordList, stagedAdded) == 0x1840, "added flag at +0x1840");
static_assert(offsetof(ObjectRecordList, enabled) == 0x1844, "enabled at +0x1844");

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
int32_t CC_THISCALL S4R_ObjectRecordList_WriteRecords(ObjectRecordList *self, void *buffer, void *file);                  /* 0x4143C0 */
void CC_THISCALL S4R_ObjectRecordList_CommitOrRemoveStagedRecord(ObjectRecordList *self);                                 /* 0x4145B0 */
ObjectRecord *CC_THISCALL S4R_ObjectRecordList_TakeRecords(ObjectRecordList *self);                                       /* 0x4170C0 */
void CC_THISCALL S4R_ObjectRecordList_ClearCounter180C(ObjectRecordList *self);                                           /* 0x415C80 */

} // namespace objects
} // namespace editor

#endif
