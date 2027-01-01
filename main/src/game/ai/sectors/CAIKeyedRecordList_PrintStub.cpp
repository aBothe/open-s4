/**
 * @file CAIKeyedRecordList_PrintStub.cpp
 * @brief CAIKeyedRecordList::PrintStub (0x50B500, thiscall, one stack argument; ret 4; namespace game::ai::sectors).
 */
#include "msvc6.h"
#include "game/ai/sectors/CAIKeyedRecordList.hpp"

namespace game::ai::sectors {

/* 0x50B500 (thiscall, one stack argument; ret 4): PrintStub. The original is a bare return: the debug dump it would write is
   not present in this build, so the port does nothing with the label. */
void CAIKeyedRecordList::PrintStub(const char *label)
{
    (void)label;
}

} /* namespace game::ai::sectors */

void CC_THISCALL S4R_CAIKeyedRecordList_PrintStub(game::ai::sectors::CAIKeyedRecordList *self, const char *label)
{
    self->PrintStub(label);
    S4R_NO_TAIL_JUMP();
}
