/* game/ecosector/CEcoTreeNode.cpp - CEcoTreeNode: ChildCount (0x4FDE80, mov eax, 4), Child (0x4FDEE0, 0 when out of range),
   NonNullChildCount (0x4FDE90), ReadKey (0x4FD9D0, reads the first two dwords as a key pair) and FindChild (0x4FDF60, thiscall,
   two arguments: the index of the first non-null child whose key equals the two arguments, -1 when none), with their thunks. */
#include "game/ecosector/CEcoTreeNode.hpp"

namespace game::ecosector {

/* 0x4FDE80: mov eax, 4; ret. */
uint32_t CEcoTreeNode::ChildCount()
{
    return 4;
}

/* 0x4FDEE0 (ret 4): the index is compared as signed; index >= ChildCount() or index < 0 returns 0, otherwise children[index]. */
uint32_t CEcoTreeNode::Child(int32_t index) const
{
    if (index >= static_cast<int32_t>(ChildCount()) || index < 0)
        return 0;
    return children[index];
}

/* 0x4FDE90: counts the children from 0 to ChildCount() - 1 whose Child(i) is non-zero. */
uint32_t CEcoTreeNode::NonNullChildCount() const
{
    uint32_t count = 0;
    const int32_t total = static_cast<int32_t>(ChildCount());
    for (int32_t i = 0; i < total; ++i) {
        if (Child(i) != 0)
            ++count;
    }
    return count;
}

/* 0x4FDFD0 (thiscall, ret 0): the first index i in 0..ChildCount() - 1 with Child(i) == 0; -1 when there is none
   (also when ChildCount() is not positive). */
int32_t CEcoTreeNode::FirstNullChildIndex() const
{
    const int32_t total = static_cast<int32_t>(ChildCount());
    for (int32_t i = 0; i < total; ++i) {
        if (Child(i) == 0)
            return i;
    }
    return -1;
}

/* 0x4FD9D0 (thiscall, two arguments, ret 8): the original reads the first two dwords of the node. */
void CEcoTreeNode::ReadKey(uint32_t *a, uint32_t *b) const
{
    *a = key0;
    *b = key1;
}

/* 0x4FDF60 (thiscall, two arguments, ret 8): walks the children in index order. A non-null child whose key pair equals
   (a, b) ends the walk with its index. The original calls ChildCount, Child and the key read (0x4FD9D0) per child. */
int32_t CEcoTreeNode::FindChild(uint32_t a, uint32_t b) const
{
    const int32_t total = static_cast<int32_t>(ChildCount());
    for (int32_t i = 0; i < total; ++i) {
        const uint32_t childPtr = Child(i);
        if (childPtr == 0)
            continue;
        uint32_t k0 = 0;
        uint32_t k1 = 0;
        reinterpret_cast<const CEcoTreeNode *>(static_cast<uintptr_t>(childPtr))->ReadKey(&k0, &k1);
        if (k0 == a && k1 == b)
            return i;
    }
    return -1;
}

} /* namespace game::ecosector */

uint32_t CC_THISCALL S4R_CEcoTreeNode_ChildCount(const game::ecosector::CEcoTreeNode *)
{
    return game::ecosector::CEcoTreeNode::ChildCount();
}

uint32_t CC_THISCALL S4R_CEcoTreeNode_Child(const game::ecosector::CEcoTreeNode *self, int32_t index)
{
    return self->Child(index);
}

uint32_t CC_THISCALL S4R_CEcoTreeNode_NonNullChildCount(const game::ecosector::CEcoTreeNode *self)
{
    return self->NonNullChildCount();
}

int32_t CC_THISCALL S4R_CEcoTreeNode_FirstNullChildIndex(const game::ecosector::CEcoTreeNode *self)
{
    const int32_t result = self->FirstNullChildIndex();
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_CEcoTreeNode_ReadKey(const game::ecosector::CEcoTreeNode *self, uint32_t *a, uint32_t *b)
{
    self->ReadKey(a, b);
}

int32_t CC_THISCALL S4R_CEcoTreeNode_FindChild(const game::ecosector::CEcoTreeNode *self, uint32_t a, uint32_t b)
{
    return self->FindChild(a, b);
}
