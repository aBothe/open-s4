/**
 * @file CAIKeyedRecordList_Reset.cpp
 * @brief CAIKeyedRecordList::Reset (0x50B510, thiscall, no argument, ret 0; namespace game::ai::sectors).
 */
#include "s4.h"
#include "game/ai/sectors/CAIKeyedRecordList.hpp"

namespace game::ai::sectors {

namespace {

/* offsets inside the head record (record 0, at kRecordBase; the unused head that FindIndex and Insert skip) */
const uint32_t kHeadKey = 0x0;
const uint32_t kHeadValue = 0x4;
const uint32_t kHeadThird = 0x8;
/* the third field of the head: the largest value, so Insert's compare stops at the head */
const uint32_t kHeadThirdSentinel = 0x7FFFFFFFu;
/* a dword after the record area (+0x188); the reset clears it, its meaning is not named */
const uint32_t kTrailingDword = 0x188;

} /* namespace */

/* 0x50B510 (thiscall, no argument, ret 0): Reset. The count (+4) and the head's key and value (+8, +0xC) become 0, the head's third
   field (+0x10) becomes 0x7FFFFFFF, and the dword at +0x188 becomes 0. The caller stores the vtable first. */
void CAIKeyedRecordList::Reset()
{
    char *base = reinterpret_cast<char *>(this);
    *reinterpret_cast<uint32_t *>(base + kCount) = 0;
    *reinterpret_cast<uint32_t *>(base + kRecordBase + kHeadKey) = 0;
    *reinterpret_cast<uint32_t *>(base + kRecordBase + kHeadValue) = 0;
    *reinterpret_cast<uint32_t *>(base + kRecordBase + kHeadThird) = kHeadThirdSentinel;
    *reinterpret_cast<uint32_t *>(base + kTrailingDword) = 0;
}

} /* namespace game::ai::sectors */

/* 0x50B510: thunk to CAIKeyedRecordList::Reset (thiscall, no argument, ret 0) */
void CC_THISCALL S4R_CAIKeyedRecordList_Reset(game::ai::sectors::CAIKeyedRecordList *self)
{
    self->Reset();
    /* not a tail call: a jump at the end would hide this function's ret 0 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
}
