/* game/ai/sectors/CAIKeyedRecordList.hpp - CAIKeyedRecordList: a short list kept inside an object, with a count dword at +4 and
   12-byte records (the key dword first). Record k (1-based, up to the count) starts at +0x8 + 12 * k. The lists of
   CAINormalSectorAI at +0x420, +0x5AC and +0x738 have this layout (their insert, 0x50B5D0, is not rebuilt yet). Namespace
   game::ai::sectors. */
#ifndef S4R_CAIKEYEDRECORDLIST_HPP
#define S4R_CAIKEYEDRECORDLIST_HPP

#include "msvc6.h"

namespace game::ai::sectors {

class CAIKeyedRecordList {
public:
    struct Record {
        uint32_t key;    /* +0x00 */
        uint32_t value;  /* +0x04 */
        uint32_t third;  /* +0x08 */
    };

    /* record 0 is the unused head; records 1 to count are in use */
    static constexpr uint32_t kRecordCount = 32;

    uint32_t dword00;                 /* +0x000: the vptr of the object the list is a view of (CAIGoalCache) */
    int32_t  count;                   /* +0x004 */
    Record   records[kRecordCount];   /* +0x008 */
    uint32_t dword188;                /* +0x188: cleared by Reset; the squad lists keep their time here */

    /* 0x50B530 (thiscall, one stack argument: the key, ret 4): the 1-based index of the first record whose key is the argument,
       searched from record 1 to the count; 0 when there is none (also when the count is below 1). */
    int32_t FindIndex(uint32_t key);
    /* 0x50B560 (thiscall, one stack argument: the 1-based index, ret 4): EraseAt. The records after the index move down by one
       (the copy is three dwords per record) and the count drops by one; an index past the count only drops the count. */
    void EraseAt(int32_t index);
    /* 0x50B5B0 (thiscall, one stack argument: the key, ret 4): RemoveKey. The record that FindIndex finds is erased; nothing
       happens when there is none. */
    void RemoveKey(uint32_t key);
    /* 0x50B5D0 (thiscall, two stack arguments: the key and the third field, ret 8): Insert. The key is removed first (RemoveKey).
       The value is the dword at +4 of the object of the key (0 or less: nothing more happens). A list that is empty gets one
       record (key, value, third). Otherwise the count is capped at 30 (0x1E) when it reaches 31 (0x1F), and the record goes in
       before the first record, from the end, whose third field is below the argument (the list is sorted by the third field,
       largest first); the records after it move up one and the count rises by one. */
    void Insert(uint32_t key, uint32_t third);

    /* 0x50B500 (thiscall, one stack argument: the label of a debug dump, ret 4): PrintStub. The original is a bare return; the sector
       AI calls it on its goal sub-objects for the debug dump, and the dump is not written in this build. */
    void PrintStub(const char *label);

    /* 0x50B510 (thiscall, no argument, ret 0): Reset. The count and the head record are cleared, the head's third field becomes
       0x7FFFFFFF, and the dword at +0x188 becomes 0 (defined in CAIKeyedRecordList_Reset.cpp). */
    void Reset();
};

static_assert(offsetof(CAIKeyedRecordList, count) == 0x004, "CAIKeyedRecordList layout");
static_assert(offsetof(CAIKeyedRecordList, records) == 0x008, "CAIKeyedRecordList layout");
static_assert(offsetof(CAIKeyedRecordList, dword188) == 0x188, "CAIKeyedRecordList layout");

}

int32_t CC_THISCALL S4R_CAIKeyedRecordList_FindIndex(game::ai::sectors::CAIKeyedRecordList *self, uint32_t key); /* 0x50B530 (thiscall, ret 4) */
void CC_THISCALL S4R_CAIKeyedRecordList_PrintStub(game::ai::sectors::CAIKeyedRecordList *self, const char *label); /* 0x50B500 (thiscall, ret 4) */
void CC_THISCALL S4R_CAIKeyedRecordList_EraseAt(game::ai::sectors::CAIKeyedRecordList *self, int32_t index);    /* 0x50B560 (thiscall, ret 4) */
void CC_THISCALL S4R_CAIKeyedRecordList_RemoveKey(game::ai::sectors::CAIKeyedRecordList *self, uint32_t key);   /* 0x50B5B0 (thiscall, ret 4) */
void CC_THISCALL S4R_CAIKeyedRecordList_Insert(game::ai::sectors::CAIKeyedRecordList *self, uint32_t key, uint32_t third); /* 0x50B5D0 (thiscall, ret 8) */
void CC_THISCALL S4R_CAIKeyedRecordList_Reset(game::ai::sectors::CAIKeyedRecordList *self); /* 0x50B510 (thiscall, ret 0) */

#endif
