/* game/ecosector/CEcoPointerList.cpp - CEcoPointerList: Size (0x4FE3E0, (end - begin) / 4, 0 when begin is null), At (0x4FE400, 0
   when out of range), FindByKey (0x4FE600, the first element whose ReadKey pair equals (a, b), 0 when none), Lookup (0x4FE4E0,
   Lookup(kind, x, y) for kinds 0x10, 0x20 and 0x40 with one to three levels of FindChild/Child) and LookupInRange (0x4FE580, Lookup at
   the centre, then over a square of radius r), with their thunks. The out-pointer slots of the key pair are local variables here; the
   caller never reads them back, so the result is the same. */
#include "engine/ExeImage.hpp"
#include "game/ecosector/CEcoPointerList.hpp"
#include "game/ecosector/CEcoTreeNode.hpp"
#include "UnwindGuard.hpp"
#include "msvc6_runtime.hpp"

namespace game::ecosector {

namespace {
constexpr uint32_t kAddSiteNodeBytes = 0x68u;                  /* the size of the node (operator new) */
/* 0x4FE710 (thiscall; ret 0xC): the library's vector::insert(pos, count, value) of the list, not rebuilt */
using PointerListInsertFn = void(CC_THISCALL *)(CEcoPointerList *self, uint32_t pos, uint32_t count, const uint32_t *value);
/* 0x4FDB80 (thiscall, three stack arguments: x, y, candidates; ret 0xC; returns al): the node's candidate pass, rebuilt as
   CEcoTreeNode::AddSiteCandidates; this call still goes through the original address (its result is not used here) */
using NodeAddSitesFn = void(CC_THISCALL *)(CEcoTreeNode *self, uint32_t x, uint32_t y, CEcoSiteCandidateList *candidates);
} /* namespace */

/* 0x4FE3E0: mov edx, [ecx + 4]; test edx, edx; jne +; xor eax, eax; ret; +: mov eax, [ecx + 8]; sub eax, edx; sar eax, 2; ret. */
uint32_t CEcoPointerList::Size() const
{
    if (begin == 0)
        return 0;
    return static_cast<uint32_t>((static_cast<int32_t>(end - begin)) >> 2);
}

/* 0x4FE400 (ret 4): the size is taken with Size(); index >= size or index < 0 returns 0; otherwise the element at begin + index * 4. */
uint32_t CEcoPointerList::At(int32_t index) const
{
    const int32_t size = static_cast<int32_t>(Size());
    if (index >= size || index < 0)
        return 0;
    return *reinterpret_cast<const uint32_t *>(begin + static_cast<uint32_t>(index) * 4);
}

/* 0x4FE600 (ret 8): for each element in order, ReadKey on it; the first whose key0 equals a and key1 equals b is returned,
   or 0 when none. The original compares key0 with its first argument and key1 with its second. */
uint32_t CEcoPointerList::FindByKey(uint32_t a, uint32_t b) const
{
    const int32_t count = static_cast<int32_t>(Size());
    for (int32_t i = 0; i < count; ++i) {
        const CEcoTreeNode *node = reinterpret_cast<const CEcoTreeNode *>(static_cast<uintptr_t>(At(i)));
        uint32_t key0 = 0;
        uint32_t key1 = 0;
        node->ReadKey(&key0, &key1);
        if (key0 == a && key1 == b)
            return At(i);
    }
    return 0;
}

/* 0x4FE4E0 (ret 0xC): kind 0x40 is a lookup at (x, y) in this list only. Kinds 0x10 and 0x20 go one or two levels into the tree.
   The top level uses (x, y) shifted right by 1 for kind < 0x40, and by 1 more for kind 0x10. The second level uses (x, y) shifted
   by 1 for kind 0x10 only. The third level, for kind 0x10, uses (x, y) unshifted. 0x20 returns the child of the second level. */
uint32_t CEcoPointerList::Lookup(int32_t kind, int32_t x, int32_t y) const
{
    int32_t topX = x;
    int32_t topY = y;
    if (kind < 0x40) {
        topX >>= 1;
        topY >>= 1;
    }
    if (kind == 0x10) {
        topX >>= 1;
        topY >>= 1;
    }
    const uint32_t top = FindByKey(static_cast<uint32_t>(topX), static_cast<uint32_t>(topY));
    if (kind == 0x40)
        return top;
    if (top == 0)
        return 0;

    int32_t midX = x;
    int32_t midY = y;
    if (kind == 0x10) {
        midX >>= 1;
        midY >>= 1;
    }
    const CEcoTreeNode *node = reinterpret_cast<const CEcoTreeNode *>(static_cast<uintptr_t>(top));
    const int32_t index = node->FindChild(static_cast<uint32_t>(midX), static_cast<uint32_t>(midY));
    if (index == -1)
        return 0;
    const uint32_t child = node->Child(index);
    if (kind == 0x20)
        return child;
    if (child == 0)
        return 0;

    const CEcoTreeNode *childNode = reinterpret_cast<const CEcoTreeNode *>(static_cast<uintptr_t>(child));
    const int32_t leaf = childNode->FindChild(static_cast<uint32_t>(x), static_cast<uint32_t>(y));
    if (leaf == -1)
        return 0;
    return childNode->Child(leaf);
}

/* 0x4FE580 (ret 0x10): Lookup at (x, y) first; if that is 0, every (x', y') with x - radius <= x' < x + radius and
   y - radius <= y' < y + radius is tried in turn, and the first non-zero result is returned. */
uint32_t CEcoPointerList::LookupInRange(int32_t kind, int32_t x, int32_t y, int32_t radius) const
{
    const uint32_t centre = Lookup(kind, x, y);
    if (centre != 0)
        return centre;
    const int32_t endX = x + radius;
    const int32_t endY = y + radius;
    for (int32_t cx = x - radius; cx < endX; ++cx) {
        for (int32_t cy = y - radius; cy < endY; ++cy) {
            const uint32_t found = Lookup(kind, cx, cy);
            if (found != 0)
                return found;
        }
    }
    return 0;
}

/* 0x4FE450 (ret 4): kind 0x40 returns Size(). Kind 0x20 adds NonNullChildCount of each element, kind 0x10 adds the dword at +0x5C
   of each element (0x4FDED0, called by address), and any other kind gives 0. */
uint32_t CEcoPointerList::CountByKind(uint32_t kind) const
{
    if (kind == 0x40u)
        return Size();
    uint32_t total = 0;
    if (kind == 0x20u) {
        for (int32_t i = 0; i < static_cast<int32_t>(Size()); ++i) {
            const CEcoTreeNode *const node = reinterpret_cast<const CEcoTreeNode *>(static_cast<uintptr_t>(At(i)));
            total += node->NonNullChildCount();
        }
        return total;
    }
    if (kind == 0x10u) {
        for (int32_t i = 0; i < static_cast<int32_t>(Size()); ++i) {
            const uint32_t element = At(i);
            total += S4R_CEcoTreeNode_LeafCount(reinterpret_cast<const CEcoTreeNode *>(static_cast<uintptr_t>(element)));
        }
        return total;
    }
    return 0;
}

/* 0x4FE2F0 (thiscall, one argument, ret 4): the element at index (At, which checks the range) is null: false. Otherwise it is destroyed
   (CEcoTreeNode::Destroy) and freed with the cdecl delete (0x5AFEF6). The last element then takes its slot (begin[index] = the last one,
   computed after the free from Size()), and end moves back by one element. The original's copy loop after that starts at its end and
   ends at once, so it runs no step and is not reproduced. The original's stack store of the new end into the argument slot is dead. */
bool CEcoPointerList::RemoveAt(int32_t index)
{
    const uint32_t element = At(index);
    if (element == 0)
        return false;
    reinterpret_cast<CEcoTreeNode *>(static_cast<uintptr_t>(element))->Destroy();
    msvc6::OperatorDelete(reinterpret_cast<void *>(static_cast<uintptr_t>(element)));
    const int32_t last = static_cast<int32_t>(Size()) - 1;
    uint32_t *const words = reinterpret_cast<uint32_t *>(static_cast<uintptr_t>(begin));
    words[index] = words[last];
    end -= 4;
    return true;
}

/* 0x4FE360 (ret 4): node = Lookup(key). The elements are walked in order: an element equal to node is removed by RemoveAt, and that
   call's bool is the result; an element whose subtree holds node (CEcoTreeNode::RemoveFromSubtree, 0x4FE670) gives true. Otherwise false. */
bool CEcoPointerList::RemoveLookupMatch(const LookupKey *key)
{
    const uint32_t node = Lookup(key->kind, key->x, key->y);
    for (int32_t i = 0; i < static_cast<int32_t>(Size()); ++i) {
        const uint32_t element = At(i);
        if (element == node)
            return RemoveAt(i);
        if (reinterpret_cast<CEcoTreeNode *>(static_cast<uintptr_t>(element))->RemoveFromSubtree(node))
            return true;
    }
    return false;
}

/* 0x4FE1D0 (thiscall, four stack arguments: kind, x, y, candidates; ret 0x10; returns al, the low byte of the index). The original's
 * paths: the elements are walked in order (the list size is read again after each one); the first non-null element whose key
 * (ReadKey) is (x >> 2, y >> 2) is the match and its index is the result. Otherwise a node of 0x68 bytes is built by the
 * constructor with (0x40, kind, x >> 2, y >> 2) (a throw in it frees the block, the original's state 0), it is inserted at the end
 * and its index (size - 1, -1 for an empty list) is the result. Either way the node gets the candidates through 0x4FDB80 with the
 * unshifted x and y. */
uint8_t CEcoPointerList::AddSite(uint32_t kind, uint32_t x, uint32_t y, CEcoSiteCandidateList *candidates)
{
    const int32_t keyX = static_cast<int32_t>(x) >> 2;
    const int32_t keyY = static_cast<int32_t>(y) >> 2;
    uint32_t node = 0;
    int32_t index = 0;
    bool matched = false;

    if (static_cast<int32_t>(Size()) > 0) {
        do {
            node = At(index);
            if (node != 0) {
                uint32_t a = 0;
                uint32_t b = 0;
                reinterpret_cast<const CEcoTreeNode *>(static_cast<uintptr_t>(node))->ReadKey(&a, &b);
                if (static_cast<int32_t>(a) == keyX && static_cast<int32_t>(b) == keyY) {
                    matched = true;
                    break;
                }
            }
            ++index;
        } while (index < static_cast<int32_t>(Size()));
    }

    if (!matched) {
        void *const block = msvc6::OperatorNew(kAddSiteNodeBytes);
        uint32_t created = 0;
        if (block != nullptr) {
            /* the state 0 of the original: a throw in the constructor frees the block only */
            msvc6::UnwindGuard onCtorThrow([block] { msvc6::OperatorDelete(block); });
            created = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(static_cast<CEcoTreeNode *>(block)->Construct(
                0x40u, kind, static_cast<uint32_t>(keyX), static_cast<uint32_t>(keyY))));
            onCtorThrow.Dismiss();
        }
        node = created;
        const uint32_t element = node;
        reinterpret_cast<PointerListInsertFn>(EXE_ADDRESS(0x004FE710))(this, end, 1u, &element);
        index = static_cast<int32_t>(Size()) - 1;
    }

    reinterpret_cast<NodeAddSitesFn>(EXE_ADDRESS(0x004FDB80))(reinterpret_cast<CEcoTreeNode *>(static_cast<uintptr_t>(node)), x, y, candidates);
    return static_cast<uint8_t>(index);
}

/* 0x4FE0F0 (ret 0): each non-null element is destroyed (CEcoTreeNode::Destroy) and freed with the cdecl delete (0x5AFEF6). The storage
   at begin is then freed, and begin, end and storageEnd are zeroed. The original's end is set to begin before the free; the free does
   not read the list, so that store is not kept. */
void CEcoPointerList::ReleaseNodes()
{
    for (int32_t i = 0; i < static_cast<int32_t>(Size()); ++i) {
        const uint32_t element = At(i);
        if (element != 0) {
            reinterpret_cast<CEcoTreeNode *>(static_cast<uintptr_t>(element))->Destroy();
            msvc6::OperatorDelete(reinterpret_cast<void *>(static_cast<uintptr_t>(element)));
        }
    }
    msvc6::OperatorDelete(reinterpret_cast<void *>(static_cast<uintptr_t>(begin)));
    begin = 0;
    end = 0;
    storageEnd = 0;
}

} /* namespace game::ecosector */

uint32_t CC_THISCALL S4R_CEcoPointerList_Size(const game::ecosector::CEcoPointerList *self)
{
    return self->Size();
}

uint32_t CC_THISCALL S4R_CEcoPointerList_At(const game::ecosector::CEcoPointerList *self, int32_t index)
{
    return self->At(index);
}

uint32_t CC_THISCALL S4R_CEcoPointerList_FindByKey(const game::ecosector::CEcoPointerList *self, uint32_t a, uint32_t b)
{
    return self->FindByKey(a, b);
}

uint32_t CC_THISCALL S4R_CEcoPointerList_Lookup(const game::ecosector::CEcoPointerList *self, int32_t kind, int32_t x, int32_t y)
{
    return self->Lookup(kind, x, y);
}

uint32_t CC_THISCALL S4R_CEcoPointerList_LookupInRange(const game::ecosector::CEcoPointerList *self, int32_t kind, int32_t x, int32_t y, int32_t radius)
{
    return self->LookupInRange(kind, x, y, radius);
}

uint32_t CC_THISCALL S4R_CEcoPointerList_CountByKind(const game::ecosector::CEcoPointerList *self, uint32_t kind)
{
    const uint32_t count = self->CountByKind(kind);
    S4R_NO_TAIL_JUMP();
    return count;
}

bool CC_THISCALL S4R_CEcoPointerList_RemoveAt(game::ecosector::CEcoPointerList *self, int32_t index)
{
    const bool removed = self->RemoveAt(index);
    S4R_NO_TAIL_JUMP();
    return removed;
}

/* 0x4FE670 hook: the original's list ecx is not read by the search, so the thunk passes the element and the target on to the node */
bool CC_THISCALL S4R_CEcoPointerList_RemoveFromSubtree(void *list, uint32_t element, uint32_t target)
{
    (void)list;
    const bool removed = reinterpret_cast<game::ecosector::CEcoTreeNode *>(static_cast<uintptr_t>(element))->RemoveFromSubtree(target);
    S4R_NO_TAIL_JUMP();
    return removed;
}

bool CC_THISCALL S4R_CEcoPointerList_RemoveLookupMatch(game::ecosector::CEcoPointerList *self, const game::ecosector::CEcoPointerList::LookupKey *key)
{
    const bool removed = self->RemoveLookupMatch(key);
    S4R_NO_TAIL_JUMP();
    return removed;
}

void CC_THISCALL S4R_CEcoPointerList_ReleaseNodes(game::ecosector::CEcoPointerList *self)
{
    self->ReleaseNodes();
    S4R_NO_TAIL_JUMP();
}

uint8_t CC_THISCALL S4R_CEcoPointerList_AddSite_4FE1D0(game::ecosector::CEcoPointerList *self, uint32_t kind, uint32_t x, uint32_t y, game::ecosector::CEcoSiteCandidateList *candidates)
{
    const uint8_t result = self->AddSite(kind, x, y, candidates);
    S4R_NO_TAIL_JUMP();
    return result;
}
