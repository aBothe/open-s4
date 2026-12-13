/**
 * @file CJobRecordList.cpp
 * @brief CJobRecordList (the VC6 vector of CJobRecord, `msvc6::Vector`)
 * @details
 *   `src/game/jobs/CJobRecordList.cpp` (with `CJobRecordList.hpp`)
 *   the insert 0x467020 (`CJobRecordList::InsertN`): the fill insert with VC6 growth (size + max(size, count)); the body is `msvc6::Vector::InsertN` in `msvc6_vector.h`.
 */

/* game/jobs/CJobRecordList.cpp - the hook of the list's insert, 0x467020 (the body is msvc6::Vector::InsertN). */
#include "msvc6.h"
#include "game/jobs/CJobRecordList.hpp"

void CC_THISCALL S4R_CJobRecordList_InsertN(game::jobs::CJobRecordList *self, game::jobs::CJobRecord *pos,
                                            unsigned count, const game::jobs::CJobRecord *value)
{
    self->InsertN(pos, count, value);
}
