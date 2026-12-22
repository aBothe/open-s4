/* game/ecosector/CEcoTripleList.hpp - CEcoTripleList: a vector of 12-byte CEcoTriple elements. The begin, end and storage
   end are at +0x04, +0x08 and +0x0C; +0x00 is not known. Insert (0x4FCD20) is the MSVC6 vector::insert(pos, count, value)
   for this element. Its callers are CEcoManager slots 45 and 46 (not rebuilt yet), so the owner and the name are provisional.
   Namespace game::ecosector. */
#ifndef S4R_CECOTRIPLELIST_HPP
#define S4R_CECOTRIPLELIST_HPP

#include "msvc6.h"
#include "game/ecosector/CEcoTriple.hpp"

namespace game::ecosector {

struct CEcoTripleList {
    /* 0x4FCD20 (thiscall, three stack arguments: pos, count, value; ret 0xC): vector::insert(pos, count, value). Uses the
       capacity when it is enough, otherwise it allocates count + size elements and moves the old ones. A count of 0 does
       nothing. */
    void Insert(CEcoTriple *pos, uint32_t count, const CEcoTriple *value);

    uint32_t unknown00;        /* +0x00: not known */
    CEcoTriple *begin;         /* +0x04: first element; 0 when empty */
    CEcoTriple *end;           /* +0x08: one past the last element */
    CEcoTriple *storageEnd;    /* +0x0C: end of the storage */
};

static_assert(sizeof(CEcoTripleList) == 0x10, "CEcoTripleList size");
static_assert(offsetof(CEcoTripleList, begin) == 0x04, "CEcoTripleList::begin");
static_assert(offsetof(CEcoTripleList, end) == 0x08, "CEcoTripleList::end");
static_assert(offsetof(CEcoTripleList, storageEnd) == 0x0C, "CEcoTripleList::storageEnd");

} /* namespace game::ecosector */

void CC_THISCALL S4R_CEcoTripleList_Insert(game::ecosector::CEcoTripleList *self, game::ecosector::CEcoTriple *pos, uint32_t count, const game::ecosector::CEcoTriple *value);
void CC_THISCALL S4R_CEcoTripleList_Insert4FD060(game::ecosector::CEcoTripleList *self, game::ecosector::CEcoTriple *pos, uint32_t count, const game::ecosector::CEcoTriple *value); /* 0x4FD060 (ret 0xC): the same insert as 0x4FCD20 */

#endif
