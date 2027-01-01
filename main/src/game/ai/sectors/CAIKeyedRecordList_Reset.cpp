/**
 * @file CAIKeyedRecordList_Reset.cpp
 * @brief CAIKeyedRecordList::Reset (0x50B510, thiscall, no argument, ret 0; namespace game::ai::sectors).
 */
#include "msvc6.h"
#include "game/CGameSettings.hpp"
#include "game/ai/sectors/CAIKeyedRecordList.hpp"

namespace game::ai::sectors {

namespace {

/* the third field of the head: the largest value, so Insert's compare stops at the head */
const uint32_t kHeadThirdSentinel = 0x7FFFFFFFu;

} /* namespace */

/* 0x50B510 (thiscall, no argument, ret 0): Reset. The count (+4) and the head's key and value (+8, +0xC) become 0, the head's third
   field (+0x10) becomes 0x7FFFFFFF, and the dword at +0x188 becomes 0. The caller stores the vtable first. */
void CAIKeyedRecordList::Reset()
{
    count = 0;
    records[0].key = 0;
    records[0].value = 0;
    records[0].third = kHeadThirdSentinel;
    dword188 = 0;
}

} /* namespace game::ai::sectors */

/* 0x50B510: thunk to CAIKeyedRecordList::Reset (thiscall, no argument, ret 0) */
void CC_THISCALL S4R_CAIKeyedRecordList_Reset(game::ai::sectors::CAIKeyedRecordList *self)
{
    self->Reset();
    /* not a tail call: a jump at the end would hide this function's ret 0 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}
