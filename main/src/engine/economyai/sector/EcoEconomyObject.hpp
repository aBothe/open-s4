/*
 * EcoEconomyObject.hpp - the economy object of EconomyAI.dll that EcoSectorStorage creates for itself (0x19807AE0 is its
 * constructor, 0x19807B00 the empty body of its destructor). The class name is a guess from the storage's comments: the
 * listings only show the two fields below, and EcoSectorStorage allocates it.
 * The object has no vtable. It is 0x328 bytes (the allocation of the storage) and not initialised beyond the two fields
 * the constructor writes.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOECONOMYOBJECT_HPP
#define S4R_ENGINE_ECONOMYAI_ECOECONOMYOBJECT_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"

namespace engine::economyai {

class EcoSectorStorage;

class EcoEconomyObject {
public:
    /* one entry of the table at +0x00 (0x28 bytes each; the count is at +0x320). Its fields are named by the lookup of
     * 0x19807BC0; the layout is the listing's. */
    struct Entry {
        int32_t key1;                    /* +0x00 */
        int32_t key2;                    /* +0x04 */
        uint8_t flag;                    /* +0x08: compared with the third argument of the lookup */
        uint8_t unknownAt09[0x03];       /* +0x09 .. +0x0B: not read */
        int32_t key4;                    /* +0x0C: compared with the fourth argument of AddOrReplaceEntry (not by the lookup) */
        int32_t resultWhenChecked;       /* +0x10: the lookup's result when CheckCode(value) is 0 */
        int32_t threshold;               /* +0x14 */
        int32_t value;                   /* +0x18: the code checked by CheckCode */
        int32_t limit;                   /* +0x1C: the lookup skips the entry when the threshold reaches it */
        int32_t valueB;                  /* +0x20: passed to ReturnsZeroForArgument */
        uint8_t unknownAt24[0x04];       /* +0x24 .. +0x27: not read */
    };

    /* 0x19807AE0 (thiscall, one argument: the storage object; ret 4; returns this): clears the entry count and stores the
     * storage at +0x324. The destructor (0x19807B00) is a single ret, so none is declared. */
    explicit EcoEconomyObject(EcoSectorStorage *storageObject) : entryCount(0), storage(storageObject) {}

    /* 0x19807C50 (thiscall, one argument: a code; ret 4; returns eax): 0 when the code's condition holds, 1 otherwise. Codes
     * above 10 give 1. The meaning of the codes is not known; the storage's counts and limits decide each case. */
    int32_t CheckCode(int32_t code);

    /* 0x19807DE0 (thiscall, one argument, not used; ret 4; returns 0): a stub. */
    int32_t ReturnsZeroForArgument(int32_t argument);

    /* 0x19807BC0 (thiscall, four arguments: key1, key2, flag, threshold; ret 0x10; returns eax): the lookup over the entries. */
    int32_t FindEntryResult(int32_t key1, int32_t key2, uint8_t flag, int32_t threshold);

    /* 0x19807B10 (thiscall, nine arguments; ret 0x24; returns al = 1): adds an entry, or replaces the entry whose key1, key2, flag
     * and key4 are equal (the matched entry is dropped from the count first, so the new one takes its place). The arguments are
     * stored in the order of the Entry fields from +0x00 (key1, key2, flag, key4, resultWhenChecked, threshold, value, limit,
     * valueB). */
    bool AddOrReplaceEntry(int32_t key1, int32_t key2, uint8_t flag, int32_t key4, int32_t resultWhenChecked, int32_t threshold,
                           int32_t value, int32_t limit, int32_t valueB);

    static constexpr int32_t kEntryCapacity = 20;

    /* the entry at index; the index is not range checked (bug of the original kept: a 21st entry overwrites entryCount) */
    Entry &EntryAt(int32_t index)
    {
        return *reinterpret_cast<Entry *>(reinterpret_cast<uint8_t *>(entries) + static_cast<uintptr_t>(index) * sizeof(Entry));
    }

    Entry entries[kEntryCapacity];       /* +0x000 */
    int32_t entryCount;                  /* +0x320: the number of entries */
    EcoSectorStorage *storage;           /* +0x324: the storage the object was built for */
};

static_assert(sizeof(EcoEconomyObject::Entry) == 0x28, "EcoEconomyObject::Entry size");
static_assert(offsetof(EcoEconomyObject::Entry, resultWhenChecked) == 0x10, "Entry::resultWhenChecked");
static_assert(offsetof(EcoEconomyObject::Entry, valueB) == 0x20, "Entry::valueB");
static_assert(offsetof(EcoEconomyObject, entryCount) == 0x320, "EcoEconomyObject::entryCount");
static_assert(offsetof(EcoEconomyObject, storage) == 0x324, "EcoEconomyObject::storage");
static_assert(sizeof(EcoEconomyObject) == 0x328, "EcoEconomyObject size");

/* hook thunks of EcoEconomyObject (original calling convention and ret N) */
EcoEconomyObject *CC_THISCALL S4R_EcoEconomyObject_Construct(EcoEconomyObject *self, EcoSectorStorage *storage);
void CC_THISCALL S4R_EcoEconomyObject_DestructorBody(EcoEconomyObject *self);
int32_t CC_THISCALL S4R_EcoEconomyObject_CheckCode(EcoEconomyObject *self, int32_t code);
int32_t CC_THISCALL S4R_EcoEconomyObject_ReturnsZeroForArgument(EcoEconomyObject *self, int32_t argument);
bool CC_THISCALL S4R_EcoEconomyObject_AddOrReplaceEntry(EcoEconomyObject *self, int32_t key1, int32_t key2, uint8_t flag,
                                                     int32_t key4, int32_t resultWhenChecked, int32_t threshold, int32_t value,
                                                     int32_t limit, int32_t valueB);
int32_t CC_THISCALL S4R_EcoEconomyObject_FindEntryResult(EcoEconomyObject *self, int32_t key1, int32_t key2, uint8_t flag,
                                                         int32_t threshold);

} /* namespace engine::economyai */

#endif
