/* game/ecosector/CEcoRecordList.hpp - CEcoRecordList: a vector of 76-byte CEcoRecord elements. The begin, end and storage
   end are at +0x04, +0x08 and +0x0C; +0x00 is not known. It is the vector that CEcoManager slot 8 pushes to through the
   insert 0x4FC7E0. The owner of the vector is not identified yet, so the name is provisional. Namespace game::ecosector. */
#ifndef S4R_CECORECORDLIST_HPP
#define S4R_CECORECORDLIST_HPP

#include "msvc6.h"
#include "game/ecosector/CEcoRecord.hpp"

namespace game::ecosector {

struct CEcoRecordList {
    /* 0x4FC7E0 (thiscall, three arguments: pos, count, value; ret 0xC): vector::insert(pos, count, value). Uses the capacity
       when it is enough (the records after pos are moved up, or the tail is copied and the rest is filled), otherwise it
       allocates count + size records and moves the old ones. A count of 0 does nothing. */
    void Insert(CEcoRecord *pos, uint32_t count, const CEcoRecord *value);

    uint32_t unknown00;             /* +0x00: not known */
    CEcoRecord *begin;              /* +0x04: first record; 0 when empty */
    CEcoRecord *end;                /* +0x08: one past the last record */
    CEcoRecord *storageEnd;         /* +0x0C: end of the storage */
};

static_assert(sizeof(CEcoRecordList) == 0x10, "CEcoRecordList size");
static_assert(offsetof(CEcoRecordList, begin) == 0x04, "CEcoRecordList::begin");
static_assert(offsetof(CEcoRecordList, end) == 0x08, "CEcoRecordList::end");
static_assert(offsetof(CEcoRecordList, storageEnd) == 0x0C, "CEcoRecordList::storageEnd");

} /* namespace game::ecosector */

void CC_THISCALL S4R_CEcoRecordList_Insert(game::ecosector::CEcoRecordList *self, game::ecosector::CEcoRecord *pos, uint32_t count, const game::ecosector::CEcoRecord *value);

#endif
