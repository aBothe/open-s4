/* game/jobs/CJobRecordList.cpp - the hook of the list's insert, 0x467020 (the body is msvc6::Vector::InsertN). */
#include "msvc6.h"
#include "game/jobs/CJobRecordList.hpp"

void CC_THISCALL S4R_CJobRecordList_InsertN(game::jobs::CJobRecordList *self, game::jobs::CJobRecord *pos,
                                            unsigned count, const game::jobs::CJobRecord *value)
{
    self->InsertN(pos, count, value);
}
