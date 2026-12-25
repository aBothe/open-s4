/* game/ecosector/CEcoTreeNode.cpp - CEcoTreeNode: ChildCount (0x4FDE80, mov eax, 4), Child (0x4FDEE0, 0 when out of range),
   NonNullChildCount (0x4FDE90), ReadKey (0x4FD9D0, reads the first two dwords as a key pair) and FindChild (0x4FDF60, thiscall,
   two arguments: the index of the first non-null child whose key equals the two arguments, -1 when none), Destroy (0x4FD920, the
   node's destructor) and RemoveFromSubtree (0x4FE670, the search that removes a descendant), with their thunks. */
#include "game/ecosector/CEcoTreeNode.hpp"
#include "game/map/MapSector.hpp"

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

/* 0x4FDF10 (thiscall, one stack argument: the index; ret 4; returns al): the child at the index is destroyed and freed, and its slot is
   zeroed. Child(index) is zero (also for an index out of range) gives false at once. The child's destructor is Destroy (0x4FD920), the
   free is the cdecl delete 0x5AFEF6 called on the child's block. */
bool CEcoTreeNode::RemoveChild(int32_t index)
{
    if (Child(index) == 0)
        return false;
    CEcoTreeNode *const child = reinterpret_cast<CEcoTreeNode *>(static_cast<uintptr_t>(children[index]));
    child->Destroy();
    msvc6::OperatorDelete(child);
    children[index] = 0;
    return true;
}

/* 0x4FD920 (thiscall, ret 0): the node's destructor. The children are visited in order; a non-null one is removed by RemoveChild
   (0x4FDF10). Then the block at +0x40 is freed (cdecl delete 0x5AFEF6, also for zero) and +0x40, +0x44 and +0x48 are zeroed.
   The SEH frame of the original only unwinds and is not reproduced. */
void CEcoTreeNode::Destroy()
{
    const int32_t total = static_cast<int32_t>(ChildCount());
    for (int32_t i = 0; i < total; ++i) {
        if (Child(i) != 0)
            RemoveChild(i);
    }
    msvc6::OperatorDelete(reinterpret_cast<void *>(static_cast<uintptr_t>(buffer40)));
    buffer40 = 0;
    unknown44 = 0;
    unknown48 = 0;
}

/* 0x4FE670 (ret 8; the list is the ecx of the original and is not read): the children are tried in two passes. Pass one: a non-null
   child equal to target is removed by 0x4FDF10 (its result is not used) and true is returned. Pass two: each non-null child is
   searched the same way by this function (the recursion passes the child and target), and the first true is returned. Otherwise false.
   The original's list in ecx is only passed on to the recursion, so it is not kept here. */
bool CEcoTreeNode::RemoveFromSubtree(uint32_t target)
{
    const int32_t total = static_cast<int32_t>(ChildCount());
    for (int32_t i = 0; i < total; ++i) {
        const uint32_t child = Child(i);
        if (child != 0 && child == target) {
            RemoveChild(i);
            return true;
        }
    }
    for (int32_t i = 0; i < total; ++i) {
        const uint32_t child = Child(i);
        if (child == 0)
            continue;
        if (reinterpret_cast<CEcoTreeNode *>(static_cast<uintptr_t>(child))->RemoveFromSubtree(target))
            return true;
    }
    return false;
}

} /* namespace game::ecosector */

void CC_THISCALL S4R_CEcoTreeNode_Destroy(game::ecosector::CEcoTreeNode *self)
{
    self->Destroy();
    S4R_NO_TAIL_JUMP();
}

bool CC_THISCALL S4R_CEcoTreeNode_RemoveChild(game::ecosector::CEcoTreeNode *self, int32_t index)
{
    const bool result = self->RemoveChild(index);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4FD8E0 (thiscall, four stack arguments; ret 0x10; returns this): the constructor of the 0x68-byte node. The original first stores
   the low byte of a1 at +0x3C and then zeroes the 0x68 bytes (rep stosd), so that store is dead and is not kept. Then key0 = a3,
   key1 = a4, arg08 = a2 and arg0C = a1 (the whole dword). Its callers are the child search code around 0x4FDE2E (it calls ChildCount
   and Child) and the pointer list's search at 0x4FE274 (it calls ReadKey); each allocates the block with 0x68 bytes first. */
game::ecosector::CEcoTreeNode *game::ecosector::CEcoTreeNode::Construct(uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4)
{
    __builtin_memset(this, 0, sizeof(CEcoTreeNode));
    key0 = a3;
    key1 = a4;
    arg08 = a2;
    arg0C = a1;
    return this;
}

game::ecosector::CEcoTreeNode *CC_THISCALL S4R_CEcoTreeNode_Construct_4FD8E0(game::ecosector::CEcoTreeNode *self, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4)
{
    game::ecosector::CEcoTreeNode *const result = self->Construct(a1, a2, a3, a4);
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_CEcoTreeNode_ChildCount(const game::ecosector::CEcoTreeNode *)
{
    return game::ecosector::CEcoTreeNode::ChildCount();
}

uint32_t CC_THISCALL S4R_CEcoTreeNode_Child(const game::ecosector::CEcoTreeNode *self, int32_t index)
{
    return self->Child(index);
}

/* 0x4FDB50 (thiscall, one stack argument: the index; ret 4): the word at 0x2C + 2 * (index >> 4), zero-extended. The original
   shifts the index arithmetically; the callers pass 0..7, so this is always words2C[0]. */
uint16_t game::ecosector::CEcoTreeNode::Word2C(int32_t index) const
{
    return words2C[index >> 4];
}

/* 0x4FDA00 (thiscall, no arguments; ret 0; al = 1). The name is a guess: a bottom-up aggregate of the subtree (see the header).
   Recursion: each non-null child is aggregated first, as the original does. Then unknown5C is zeroed and the kind decides. */
bool game::ecosector::CEcoTreeNode::Aggregate()
{
    const int32_t total = static_cast<int32_t>(ChildCount());
    for (int32_t i = 0; i < total; ++i) {
        const uint32_t childPtr = Child(i);
        if (childPtr != 0)
            reinterpret_cast<CEcoTreeNode *>(static_cast<uintptr_t>(childPtr))->Aggregate();
    }

    unknown5C = 0;
    if (arg0C == 0x10) {
        /* the 42-byte cell record of cell = (key1 << 6) + key0 (32-bit wrap, as the original's shl and add) */
        const uint32_t cell = (key1 << 6) + key0;
        uint8_t record[0x2A];
        __builtin_memcpy(record, &game::map::MapSector::Record(cell), sizeof(record));
        __builtin_memcpy(field2C, record, 16);
        for (uint32_t i = 0; i < 7; ++i)
            field10[i] = record[0x20 + i];
        return true;
    }

    if (arg0C == 0x20 || arg0C == 0x40) {
        for (uint32_t i = 0; i < 4; ++i)
            field2C[i] = 0;
        if (arg0C == 0x20)
            unknown5C = NonNullChildCount();
        for (int32_t j = 0; j < total; ++j) {
            const uint32_t childPtr = Child(j);
            if (childPtr == 0)
                continue;
            const CEcoTreeNode *child = reinterpret_cast<const CEcoTreeNode *>(static_cast<uintptr_t>(childPtr));
            for (int32_t k = 0; k < 8; ++k)
                words2C[k] = static_cast<uint16_t>(words2C[k] + child->Word2C(k));
            if (arg0C == 0x40)
                unknown5C += child->Unknown5C();
        }
    }
    return true;
}

/* 0x4FDED0 (thiscall, no arguments; ret 0): the dword at +0x5C of the node (a single load in the original) */
uint32_t game::ecosector::CEcoTreeNode::Unknown5C() const
{
    return unknown5C;
}

uint32_t CC_THISCALL S4R_CEcoTreeNode_Unknown5C(const game::ecosector::CEcoTreeNode *self)
{
    const uint32_t result = self->Unknown5C();
    S4R_NO_TAIL_JUMP();
    return result;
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

uint16_t CC_THISCALL S4R_CEcoTreeNode_Word2C(const game::ecosector::CEcoTreeNode *self, int32_t index)
{
    const uint16_t result = self->Word2C(index);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_CEcoTreeNode_Aggregate(game::ecosector::CEcoTreeNode *self)
{
    const bool result = self->Aggregate();
    S4R_NO_TAIL_JUMP();
    return result;
}
