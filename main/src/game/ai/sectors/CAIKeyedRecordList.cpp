/**
 * @file CAIKeyedRecordList.cpp
 * @brief CAIKeyedRecordList (game/ai/sectors/CAIKeyedRecordList.hpp): the search of the keyed record list.
 */
#include "s4.h"
#include "game/ai/sectors/CAIKeyedRecordList.hpp"

namespace game::ai::sectors {

/* 0x50B530 (thiscall, one stack argument: the key, ret 4): FindIndex. Records 1 to the count are compared in order. */
int32_t CAIKeyedRecordList::FindIndex(uint32_t key)
{
    const char *base = reinterpret_cast<const char *>(this);
    const int32_t count = *reinterpret_cast<const int32_t *>(base + kCount);
    for (int32_t index = 1; index <= count; ++index) {
        const uint32_t recordKey = *reinterpret_cast<const uint32_t *>(base + kRecordBase + kRecordStride * index);
        if (recordKey == key)
            return index;
    }
    return 0;
}

} /* namespace game::ai::sectors */

/* 0x50B530: thunk to CAIKeyedRecordList::FindIndex (thiscall, one stack argument, ret 4) */
int32_t CC_THISCALL S4R_CAIKeyedRecordList_FindIndex(game::ai::sectors::CAIKeyedRecordList *self, uint32_t key)
{
    const int32_t result = self->FindIndex(key);
    /* not a tail call: a jump at the end would hide this function's ret 4 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
    return result;
}
