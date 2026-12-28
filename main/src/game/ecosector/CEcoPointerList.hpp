/* game/ecosector/CEcoPointerList.hpp - CEcoPointerList: a list of 32-bit values (begin at +0x04, end at +0x08, 4 bytes per element),
   read by the helpers 0x4FE3E0 (size) and 0x4FE400 (element at index, 0 when out of range). The elements are tree nodes
   (CEcoTreeNode). FindByKey (0x4FE600) searches them by key pair, and Lookup (0x4FE4E0) and LookupInRange (0x4FE580) walk the
   tree levels by a kind (0x10, 0x20, 0x40). The owner of the list is not identified yet; the type and its layout are
   provisional. Bytes +0x00..+0x03 and the rest of the object are not known. Namespace game::ecosector. */
#ifndef S4R_CECOPOINTERLIST_HPP
#define S4R_CECOPOINTERLIST_HPP

#include "msvc6.h"

namespace game::ecosector {

struct CEcoSiteCandidateList;

class CEcoPointerList {
public:
    uint32_t Size() const;                  /* 0x4FE3E0 (thiscall, ret 0): (end - begin) / 4, or 0 when begin is null */
    uint32_t At(int32_t index) const;       /* 0x4FE400 (thiscall, ret 4): the element at index, or 0 when index is out of 0..Size() */
    /* 0x4FE430 (thiscall, one argument: the index; ret 4): At(index); a null element gives 0; otherwise CEcoTreeNode::Aggregate
       (0x4FDA00, called by address) runs on it and its eax is returned. */
    uint32_t AggregateAt(int32_t index);
    uint32_t FindByKey(uint32_t a, uint32_t b) const;  /* 0x4FE600 (thiscall, two arguments, ret 8): the first element whose key pair (ReadKey) equals (a, b); 0 when none */
    uint32_t Lookup(int32_t kind, int32_t x, int32_t y) const;  /* 0x4FE4E0 (thiscall, three arguments, ret 0xC): the node at (x, y) for the kind (see the .cpp); 0 when none */
    uint32_t LookupInRange(int32_t kind, int32_t x, int32_t y, int32_t radius) const;  /* 0x4FE580 (thiscall, four arguments, ret 0x10): Lookup at (x, y), then every (x', y') in [x - radius, x + radius) */

    /* the key of Lookup as the caller stores it: the position x and y, the kind (see Lookup) at +0x0C; +0x08 is not known */
    struct LookupKey {
        int32_t x;                          /* +0x00 */
        int32_t y;                          /* +0x04 */
        int32_t unknown08;                  /* +0x08: not known */
        int32_t kind;                       /* +0x0C */
    };

    /* 0x4FE450 (thiscall, one argument: the kind; ret 4): kind 0x40 gives Size(); kind 0x20 sums NonNullChildCount over the
       elements; kind 0x10 sums the dword at +0x5C of each element (0x4FDED0, called by address); any other kind gives 0. */
    uint32_t CountByKind(uint32_t kind) const;

    /* 0x4FE2F0 (thiscall, one argument: the index; ret 4): when the index is in range the element there is destroyed
       (CEcoTreeNode::Destroy) and freed (cdecl delete 0x5AFEF6), the last element takes its slot and end moves back by one; true.
       An index out of range (the element is null) gives false. */
    bool RemoveAt(int32_t index);

    /* 0x4FE360 (thiscall, one argument: the key; ret 4): node = Lookup(key). When an element equals node, that element is removed
       by RemoveAt and its result is returned. Otherwise, for each element in order, when the element's subtree holds node
       (CEcoTreeNode::RemoveFromSubtree, 0x4FE670), true is returned. Otherwise false. */
    bool RemoveLookupMatch(const LookupKey *key);

    /* 0x4FE1D0 (thiscall, four stack arguments: kind, x, y, candidates; ret 0x10; returns al, the low byte of the index): the
       element whose key (ReadKey) is (x >> 2, y >> 2) is looked for; when found, its index is the result. Otherwise a new node is
       built (0x68 bytes) with (0x40, kind, x >> 2, y >> 2), appended to the list and its index (size - 1) is the result. The node
       then gets the candidates through 0x4FDB80 (node, x, y, candidates), with the unshifted x and y. The name is a guess. */
    uint8_t AddSite(uint32_t kind, uint32_t x, uint32_t y, CEcoSiteCandidateList *candidates);

    /* 0x4FE0F0 (thiscall, no arguments; ret 0): destroys each non-null element (CEcoTreeNode::Destroy, then the cdecl delete),
       frees the storage at begin with the cdecl delete, and zeroes begin, end and storageEnd. The list's own SEH frame is not
       reproduced: it has no try state changes and no catch. The dead copy loop of the original is not reproduced (it never runs). */
    void ReleaseNodes();

    uint8_t unknown00[4];                   /* +0x00: not known */
    uint32_t begin;                         /* +0x04: first element; 0 when the list is empty */
    uint32_t end;                           /* +0x08: one past the last element */
    uint32_t storageEnd;                    /* +0x0C: end of the storage (zeroed by ReleaseNodes) */
};

static_assert(offsetof(CEcoPointerList, begin) == 0x04, "CEcoPointerList::begin");
static_assert(offsetof(CEcoPointerList, end) == 0x08, "CEcoPointerList::end");
static_assert(offsetof(CEcoPointerList, storageEnd) == 0x0C, "CEcoPointerList::storageEnd");

} /* namespace game::ecosector */

uint32_t CC_THISCALL S4R_CEcoPointerList_Size(const game::ecosector::CEcoPointerList *self);
uint32_t CC_THISCALL S4R_CEcoPointerList_At(const game::ecosector::CEcoPointerList *self, int32_t index);
uint32_t CC_THISCALL S4R_CEcoPointerList_FindByKey(const game::ecosector::CEcoPointerList *self, uint32_t a, uint32_t b);
uint32_t CC_THISCALL S4R_CEcoPointerList_Lookup(const game::ecosector::CEcoPointerList *self, int32_t kind, int32_t x, int32_t y);
uint32_t CC_THISCALL S4R_CEcoPointerList_LookupInRange(const game::ecosector::CEcoPointerList *self, int32_t kind, int32_t x, int32_t y, int32_t radius);
uint32_t CC_THISCALL S4R_CEcoPointerList_CountByKind(const game::ecosector::CEcoPointerList *self, uint32_t kind); /* 0x4FE450 */
bool CC_THISCALL S4R_CEcoPointerList_RemoveAt(game::ecosector::CEcoPointerList *self, int32_t index); /* 0x4FE2F0 (ret 4) */
bool CC_THISCALL S4R_CEcoPointerList_RemoveFromSubtree(void *list, uint32_t element, uint32_t target); /* 0x4FE670 (ecx: the list, unused; ret 8) */
bool CC_THISCALL S4R_CEcoPointerList_RemoveLookupMatch(game::ecosector::CEcoPointerList *self, const game::ecosector::CEcoPointerList::LookupKey *key); /* 0x4FE360 */
uint8_t CC_THISCALL S4R_CEcoPointerList_AddSite_4FE1D0(game::ecosector::CEcoPointerList *self, uint32_t kind, uint32_t x, uint32_t y, game::ecosector::CEcoSiteCandidateList *candidates); /* 0x4FE1D0 (ret 0x10) */
void CC_THISCALL S4R_CEcoPointerList_ReleaseNodes(game::ecosector::CEcoPointerList *self); /* 0x4FE0F0 */
uint32_t CC_THISCALL S4R_CEcoPointerList_AggregateAt_4FE430(game::ecosector::CEcoPointerList *self, int32_t index); /* 0x4FE430 (ret 4) */

#endif
