/* game/ecosector/CEcoPointerList.hpp - CEcoPointerList: a list of 32-bit values (begin at +0x04, end at +0x08, 4 bytes per element),
   read by the helpers 0x4FE3E0 (size) and 0x4FE400 (element at index, 0 when out of range). The elements are tree nodes
   (CEcoTreeNode). FindByKey (0x4FE600) searches them by key pair, and Lookup (0x4FE4E0) and LookupInRange (0x4FE580) walk the
   tree levels by a kind (0x10, 0x20, 0x40). The owner of the list is not identified yet; the type and its layout are
   provisional. Bytes +0x00..+0x03 and the rest of the object are not known. Namespace game::ecosector. */
#ifndef S4R_CECOPOINTERLIST_HPP
#define S4R_CECOPOINTERLIST_HPP

#include "msvc6.h"

namespace game::ecosector {

class CEcoPointerList {
public:
    uint32_t Size() const;                  /* 0x4FE3E0 (thiscall, ret 0): (end - begin) / 4, or 0 when begin is null */
    uint32_t At(int32_t index) const;       /* 0x4FE400 (thiscall, ret 4): the element at index, or 0 when index is out of 0..Size() */
    uint32_t FindByKey(uint32_t a, uint32_t b) const;  /* 0x4FE600 (thiscall, two arguments, ret 8): the first element whose key pair (ReadKey) equals (a, b); 0 when none */
    uint32_t Lookup(int32_t kind, int32_t x, int32_t y) const;  /* 0x4FE4E0 (thiscall, three arguments, ret 0xC): the node at (x, y) for the kind (see the .cpp); 0 when none */
    uint32_t LookupInRange(int32_t kind, int32_t x, int32_t y, int32_t radius) const;  /* 0x4FE580 (thiscall, four arguments, ret 0x10): Lookup at (x, y), then every (x', y') in [x - radius, x + radius) */

    uint8_t unknown00[4];                   /* +0x00: not known */
    uint32_t begin;                         /* +0x04: first element; 0 when the list is empty */
    uint32_t end;                           /* +0x08: one past the last element */
};

static_assert(offsetof(CEcoPointerList, begin) == 0x04, "CEcoPointerList::begin");
static_assert(offsetof(CEcoPointerList, end) == 0x08, "CEcoPointerList::end");

} /* namespace game::ecosector */

uint32_t CC_THISCALL S4R_CEcoPointerList_Size(const game::ecosector::CEcoPointerList *self);
uint32_t CC_THISCALL S4R_CEcoPointerList_At(const game::ecosector::CEcoPointerList *self, int32_t index);
uint32_t CC_THISCALL S4R_CEcoPointerList_FindByKey(const game::ecosector::CEcoPointerList *self, uint32_t a, uint32_t b);
uint32_t CC_THISCALL S4R_CEcoPointerList_Lookup(const game::ecosector::CEcoPointerList *self, int32_t kind, int32_t x, int32_t y);
uint32_t CC_THISCALL S4R_CEcoPointerList_LookupInRange(const game::ecosector::CEcoPointerList *self, int32_t kind, int32_t x, int32_t y, int32_t radius);

#endif
