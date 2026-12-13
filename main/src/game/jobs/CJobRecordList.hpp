/* game/jobs/CJobRecordList.hpp - CJobRecordList (a guess, no RTTI: the list of the job gate): the VC6 vector of
   CJobRecord, laid out as msvc6::Vector (first at +0x4, last at +0x8, end at +0xC of the list; in a CJobGate the list
   is at +0xB0, so its first, last and end are at +0xB4, +0xB8 and +0xBC). The insert of the original (0x467020) is
   msvc6::Vector::InsertN. */
#ifndef S4R_JOBRECORDLIST_HPP
#define S4R_JOBRECORDLIST_HPP

#include "msvc6.h"
#include "msvc6_vector.h"
#include "game/jobs/CJobRecord.hpp"

namespace game::jobs {

typedef msvc6::Vector<CJobRecord> CJobRecordList;

static_assert(sizeof(CJobRecordList) == 0x10, "the list is the VC6 vector, 0x10 bytes");

}

/* the hook entry for 0x467020 (thiscall: the list in ecx; three stack arguments, the position, the count and the
   value; ret 0xC) */
void CC_THISCALL S4R_CJobRecordList_InsertN(game::jobs::CJobRecordList *self, game::jobs::CJobRecord *pos,
                                            unsigned count, const game::jobs::CJobRecord *value);

#endif
