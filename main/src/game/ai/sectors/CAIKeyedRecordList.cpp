/**
 * @file CAIKeyedRecordList.cpp
 * @brief CAIKeyedRecordList (game/ai/sectors/CAIKeyedRecordList.hpp): the search of the keyed record list.
 */
#include "msvc6.h"
#include "game/ai/sectors/CAIKeyedRecordList.hpp"
#include "game/ai/AIObjectTable.hpp"

namespace game::ai::sectors {

/* 0x50B530 (thiscall, one stack argument: the key, ret 4): FindIndex. Records 1 to the count are compared in order. */
int32_t CAIKeyedRecordList::FindIndex(uint32_t key)
{
    for (int32_t index = 1; index <= count; ++index) {
        if (records[index].key == key)
            return index;
    }
    return 0;
}

/* 0x50B560 (thiscall, one stack argument: the 1-based index, ret 4): EraseAt. Records m = index to count - 1 take the record m + 1
   (three dwords each); then the count drops by one. With index = count the loop does nothing and only the count drops. */
void CAIKeyedRecordList::EraseAt(int32_t index)
{
    for (int32_t m = index; m < count; ++m) {
        Record &dst = records[m];
        const Record &src = records[m + 1];
        dst.key = src.key;
        dst.value = src.value;
        dst.third = src.third;
    }
    --count;
}

/* 0x50B5B0 (thiscall, one stack argument: the key, ret 4): RemoveKey. */
void CAIKeyedRecordList::RemoveKey(uint32_t key)
{
    const int32_t index = FindIndex(key);
    if (index != 0)
        EraseAt(index);
}

/* 0x50B5D0 (thiscall, two stack arguments: the key and the third field, ret 8): Insert. The value (the dword at +4 of the object
   of the key, ObjectDword4 0x508230) must be positive. The position starts after the last record and moves up while the third
   field is larger than the record before it (the list has no bound check there, as the original). With the position at or
   before the count, the records from the count down to it move up one. The record goes in at the position, and the count rises. */
void CAIKeyedRecordList::Insert(uint32_t key, uint32_t third)
{
    RemoveKey(key);
    const int32_t value = static_cast<int32_t>(S4R_AIObjectTable_Dword4(static_cast<int32_t>(key)));
    if (value <= 0)
        return;

    if (count <= 0) {
        count = 1;
        Record &r = records[1];
        r.key = key;
        r.value = static_cast<uint32_t>(value);
        r.third = third;
        return;
    }
    if (count >= 0x1F)
        count = 0x1E;

    const int32_t oldCount = count;
    int32_t pos = oldCount + 1;
    /* record 0 is the unused head, as in the original. The third fields are signed (the caller passes a negated distance), so
       the compare is signed, as the original's jg. */
    while (static_cast<int32_t>(third) > static_cast<int32_t>(records[pos - 1].third))
        --pos;

    if (oldCount >= pos) {
        for (int32_t m = oldCount; m >= pos; --m) {
            Record &dst = records[m + 1];
            const Record &src = records[m];
            dst.key = src.key;
            dst.value = src.value;
            dst.third = src.third;
        }
    }
    Record &r = records[pos];
    r.key = key;
    r.value = static_cast<uint32_t>(value);
    r.third = third;
    count = oldCount + 1;
}

} /* namespace game::ai::sectors */

/* 0x50B530: thunk to CAIKeyedRecordList::FindIndex (thiscall, one stack argument, ret 4) */
int32_t CC_THISCALL S4R_CAIKeyedRecordList_FindIndex(game::ai::sectors::CAIKeyedRecordList *self, uint32_t key)
{
    const int32_t result = self->FindIndex(key);
    /* not a tail call: a jump at the end would hide this function's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x50B560: thunk to CAIKeyedRecordList::EraseAt (thiscall, one stack argument, ret 4) */
void CC_THISCALL S4R_CAIKeyedRecordList_EraseAt(game::ai::sectors::CAIKeyedRecordList *self, int32_t index)
{
    self->EraseAt(index);
    S4R_NO_TAIL_JUMP();
}

/* 0x50B5B0: thunk to CAIKeyedRecordList::RemoveKey (thiscall, one stack argument, ret 4) */
void CC_THISCALL S4R_CAIKeyedRecordList_RemoveKey(game::ai::sectors::CAIKeyedRecordList *self, uint32_t key)
{
    self->RemoveKey(key);
    S4R_NO_TAIL_JUMP();
}

/* 0x50B5D0: thunk to CAIKeyedRecordList::Insert (thiscall, two stack arguments, ret 8) */
void CC_THISCALL S4R_CAIKeyedRecordList_Insert(game::ai::sectors::CAIKeyedRecordList *self, uint32_t key, uint32_t third)
{
    self->Insert(key, third);
    S4R_NO_TAIL_JUMP();
}
