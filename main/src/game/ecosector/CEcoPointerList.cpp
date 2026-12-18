/* game/ecosector/CEcoPointerList.cpp - CEcoPointerList: Size (0x4FE3E0, (end - begin) / 4, 0 when begin is null), At (0x4FE400, 0
   when out of range), FindByKey (0x4FE600, the first element whose ReadKey pair equals (a, b), 0 when none), Lookup (0x4FE4E0,
   Lookup(kind, x, y) for kinds 0x10, 0x20 and 0x40 with one to three levels of FindChild/Child) and LookupInRange (0x4FE580, Lookup at
   the centre, then over a square of radius r), with their thunks. The out-pointer slots of the key pair are local variables here; the
   caller never reads them back, so the result is the same. */
#include "game/ecosector/CEcoPointerList.hpp"
#include "game/ecosector/CEcoTreeNode.hpp"

namespace game::ecosector {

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
