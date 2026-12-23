/* game/ecosector/CEcoListItemList.hpp - CEcoListItemList: a vector of 36-byte CEcoListItem elements. The begin, end and storage
   end are at +0x04, +0x08 and +0x0C; +0x00 is not known. The owner of the vector is not identified yet, so the name is
   provisional. Namespace game::ecosector. */
#ifndef S4R_CECOLISTITEMLIST_HPP
#define S4R_CECOLISTITEMLIST_HPP

#include "msvc6.h"
#include "game/ecosector/CEcoListItem.hpp"

namespace game::ecosector {

struct CEcoListItemList {
    /* 0x4FC4A0 (thiscall, three arguments: pos, count, value; ret 0xC): vector::insert(pos, count, value). Uses the capacity
       when it is enough (the elements after pos are moved up, or the tail is copied and the rest is filled), otherwise it
       allocates size + max(size, count) elements and moves the old ones. A count of 0 does nothing. */
    void Insert(CEcoListItem *pos, uint32_t count, const CEcoListItem *value);

    /* 0x4FC1B0 (thiscall, no arguments; ret 0): ReleaseVectors on each element, the storage at begin freed with the cdecl delete,
       and begin, end and storageEnd zeroed. */
    void ReleaseStorage();

    uint32_t unknown00;            /* +0x00: not known */
    CEcoListItem *begin;           /* +0x04: first element; 0 when empty */
    CEcoListItem *end;             /* +0x08: one past the last element */
    CEcoListItem *storageEnd;      /* +0x0C: end of the storage */
};

static_assert(sizeof(CEcoListItemList) == 0x10, "CEcoListItemList size");
static_assert(offsetof(CEcoListItemList, begin) == 0x04, "CEcoListItemList::begin");
static_assert(offsetof(CEcoListItemList, end) == 0x08, "CEcoListItemList::end");
static_assert(offsetof(CEcoListItemList, storageEnd) == 0x0C, "CEcoListItemList::storageEnd");

} /* namespace game::ecosector */

void CC_THISCALL S4R_CEcoListItemList_Insert(game::ecosector::CEcoListItemList *self, game::ecosector::CEcoListItem *pos, uint32_t count, const game::ecosector::CEcoListItem *value);
void CC_THISCALL S4R_CEcoListItemList_ReleaseStorage(game::ecosector::CEcoListItemList *self); /* 0x4FC1B0 */

#endif
