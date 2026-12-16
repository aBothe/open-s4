/* game/ecosector/CEcoPointerList.hpp - CEcoPointerList: a list of 32-bit values (begin at +0x04, end at +0x08, 4 bytes per element),
   read by the helpers 0x4FE3E0 (size) and 0x4FE400 (element at index, 0 when out of range). The owner of the list is not
   identified yet; the type and its layout are provisional. Bytes +0x00..+0x03 and the rest of the object are not known.
   Namespace game::ecosector. */
#ifndef S4R_CECOPOINTERLIST_HPP
#define S4R_CECOPOINTERLIST_HPP

#include "msvc6.h"

namespace game::ecosector {

class CEcoPointerList {
public:
    uint32_t Size() const;                  /* 0x4FE3E0 (thiscall, ret 0): (end - begin) / 4, or 0 when begin is null */
    uint32_t At(int32_t index) const;       /* 0x4FE400 (thiscall, ret 4): the element at index, or 0 when index is out of 0..Size() */

    uint8_t unknown00[4];                   /* +0x00: not known */
    uint32_t begin;                         /* +0x04: first element; 0 when the list is empty */
    uint32_t end;                           /* +0x08: one past the last element */
};

static_assert(offsetof(CEcoPointerList, begin) == 0x04, "CEcoPointerList::begin");
static_assert(offsetof(CEcoPointerList, end) == 0x08, "CEcoPointerList::end");

} /* namespace game::ecosector */

uint32_t CC_THISCALL S4R_CEcoPointerList_Size(const game::ecosector::CEcoPointerList *self);
uint32_t CC_THISCALL S4R_CEcoPointerList_At(const game::ecosector::CEcoPointerList *self, int32_t index);

#endif
