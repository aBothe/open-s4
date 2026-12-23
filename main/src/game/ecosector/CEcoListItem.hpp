/* game/ecosector/CEcoListItem.hpp - CEcoListItem (provisional name): the 36-byte element (0x24) of a vector that CEcoManager's
   slot 66 helpers and the insert 0x4FC4A0 move around. It holds a word key at +0x00, a flag byte at +0x04, a dword vector at
   +0x08 (begin, end, storage end) and a byte vector at +0x18 (begin, end, storage end), with one byte at +0x14 between them.
   The meaning of the fields is not known yet; the name and the layout are provisional. Namespace game::ecosector. */
#ifndef S4R_CECOLISTITEM_HPP
#define S4R_CECOLISTITEM_HPP

#include "msvc6.h"

namespace game::ecosector {

struct CEcoListItem {
    static void CopyConstruct(CEcoListItem *dst, const CEcoListItem *src); /* 0x4FD3C0 (cdecl, two arguments, ret 0): copies src into dst,
        which must be raw storage; both vectors get fresh allocations of their source size, and the copy is skipped when dst is null.
        The original is an element copy with an SEH frame, which is dropped here. */
    CEcoListItem &Assign(const CEcoListItem &src); /* the assignment the insert uses on live elements (no address): copies the word key,
        then assigns the dword vector (AssignIds) and the byte vector (AssignBytes).
        The flag and the tag byte are not copied, as in the original. */
    void AssignIds(const CEcoListItem &src);       /* 0x4FD590 (thiscall, one argument, ret 4): operator= of the dword vector ids */
    void AssignBytes(const CEcoListItem &src);     /* 0x4FD720 (thiscall, one argument, ret 4): operator= of the byte vector bytes */
    void ReleaseVectors();                         /* the element destructor body of 0x4F7AF0 (not hooked, called only by the insert):
        frees the byte vector and then the dword vector, and zeroes both headers. */

    uint16_t key;              /* +0x00: not known, copied as a word */
    uint8_t  pad02[2];         /* +0x02: padding, not copied by the original */
    uint8_t  flag;             /* +0x04: not known */
    uint32_t *ids;             /* +0x08: begin of the dword vector */
    uint32_t *idsEnd;          /* +0x0C: end of the dword vector */
    uint32_t *idsStorageEnd;   /* +0x10: storage end of the dword vector */
    uint8_t  tag;              /* +0x14: not known */
    uint8_t  *bytes;           /* +0x18: begin of the byte vector */
    uint8_t  *bytesEnd;        /* +0x1C: end of the byte vector */
    uint8_t  *bytesStorageEnd; /* +0x20: storage end of the byte vector */
};

static_assert(sizeof(CEcoListItem) == 0x24, "CEcoListItem size");
static_assert(offsetof(CEcoListItem, key) == 0x00, "CEcoListItem::key");
static_assert(offsetof(CEcoListItem, flag) == 0x04, "CEcoListItem::flag");
static_assert(offsetof(CEcoListItem, ids) == 0x08, "CEcoListItem::ids");
static_assert(offsetof(CEcoListItem, tag) == 0x14, "CEcoListItem::tag");
static_assert(offsetof(CEcoListItem, bytes) == 0x18, "CEcoListItem::bytes");

} /* namespace game::ecosector */

void CC_CDECL S4R_CEcoListItem_CopyConstruct(game::ecosector::CEcoListItem *dst, const game::ecosector::CEcoListItem *src);
void CC_THISCALL S4R_CEcoListItem_ReleaseVectors(game::ecosector::CEcoListItem *self); /* 0x4F7AF0 */

#endif
