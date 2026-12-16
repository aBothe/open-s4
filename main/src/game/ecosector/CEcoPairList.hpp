/* game/ecosector/CEcoPairList.hpp - CEcoPairList: a vector of 8-byte items (two dwords each): begin, end and storage end
   at +0x00, +0x04 and +0x08. It is the inner vector at +0x40 of CEcoRecord. The owner's meaning of the items is not known.
   Namespace game::ecosector. */
#ifndef S4R_CECOPAIRLIST_HPP
#define S4R_CECOPAIRLIST_HPP

#include "msvc6.h"

namespace game::ecosector {

struct CEcoPairList {
    CEcoPairList &Assign(const CEcoPairList &src);  /* 0x4FBFF0 (thiscall, one argument, ret 4, returns this): operator= */

    uint32_t *begin;        /* +0x00: first item; 0 when empty */
    uint32_t *end;          /* +0x04: one past the last item */
    uint32_t *storageEnd;   /* +0x08: end of the storage */
};

static_assert(sizeof(CEcoPairList) == 0x0C, "CEcoPairList size");
static_assert(offsetof(CEcoPairList, end) == 0x04, "CEcoPairList::end");
static_assert(offsetof(CEcoPairList, storageEnd) == 0x08, "CEcoPairList::storageEnd");

} /* namespace game::ecosector */

game::ecosector::CEcoPairList *CC_THISCALL S4R_CEcoPairList_Assign(game::ecosector::CEcoPairList *self, const game::ecosector::CEcoPairList *src);

#endif
