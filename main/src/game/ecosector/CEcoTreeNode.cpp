#include "game/ecosector/CEcoTreeNode.hpp"
#include "game/map/MapSector.hpp"

namespace game::ecosector {

/* 0x4FDE80 (ret 0) */
uint32_t CEcoTreeNode::ChildCount()
{
    return 4;
}

/* 0x4FDEE0 (ret 4) */
uint32_t CEcoTreeNode::Child(int32_t index) const
{
    if (index >= static_cast<int32_t>(ChildCount()) || index < 0)
        return 0;
    return children[index];
}

/* 0x4FDE90 (thiscall, ret 0) */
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

/* 0x4FDFD0 (thiscall, ret 0) */
int32_t CEcoTreeNode::FirstNullChildIndex() const
{
    const int32_t total = static_cast<int32_t>(ChildCount());
    for (int32_t i = 0; i < total; ++i) {
        if (Child(i) == 0)
            return i;
    }
    return -1;
}

/* 0x4FD9D0 (thiscall, two arguments, ret 8) */
void CEcoTreeNode::ReadKey(uint32_t *outX, uint32_t *outY) const
{
    *outX = x;
    *outY = y;
}

/* 0x4FDF60 (thiscall, two arguments, ret 8) */
int32_t CEcoTreeNode::FindChild(uint32_t childX, uint32_t childY) const
{
    const int32_t total = static_cast<int32_t>(ChildCount());
    for (int32_t i = 0; i < total; ++i) {
        const uint32_t childAddress = Child(i);
        if (childAddress == 0)
            continue;
        uint32_t foundX = 0;
        uint32_t foundY = 0;
        reinterpret_cast<const CEcoTreeNode *>(static_cast<uintptr_t>(childAddress))->ReadKey(&foundX, &foundY);
        if (foundX == childX && foundY == childY)
            return i;
    }
    return -1;
}

/* 0x4FDF10 (thiscall, one stack argument: the index; ret 4; returns al) */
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

/* 0x4FD920 (thiscall, ret 0) */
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

/* 0x4FE670 (ret 8; the list is the ecx of the original and is not read): all direct children are tried before any
   subtree */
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

/* 0x4FD8E0 (thiscall, four stack arguments; ret 0x10; returns this): the original's store of the level byte at +0x3C
   before it zeroes the node is dead and is not kept */
game::ecosector::CEcoTreeNode *game::ecosector::CEcoTreeNode::Construct(uint32_t nodeLevel, uint32_t second, uint32_t nodeX, uint32_t nodeY)
{
    __builtin_memset(this, 0, sizeof(CEcoTreeNode));
    x = nodeX;
    y = nodeY;
    arg08 = second;
    level = nodeLevel;
    return this;
}

game::ecosector::CEcoTreeNode *CC_THISCALL S4R_CEcoTreeNode_Construct(game::ecosector::CEcoTreeNode *self, uint32_t nodeLevel, uint32_t second, uint32_t nodeX, uint32_t nodeY)
{
    game::ecosector::CEcoTreeNode *const result = self->Construct(nodeLevel, second, nodeX, nodeY);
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

/* 0x4FDB50 (thiscall, one stack argument: the index; ret 4) */
uint16_t game::ecosector::CEcoTreeNode::HistogramWord(int32_t index) const
{
    return histogram[index >> 4];
}

/* 0x4FDA00 (thiscall, no arguments; ret 0; al = 1) */
bool game::ecosector::CEcoTreeNode::Aggregate()
{
    const int32_t total = static_cast<int32_t>(ChildCount());
    for (int32_t i = 0; i < total; ++i) {
        const uint32_t childAddress = Child(i);
        if (childAddress != 0)
            reinterpret_cast<CEcoTreeNode *>(static_cast<uintptr_t>(childAddress))->Aggregate();
    }

    leafCount = 0;
    if (level == 0x10) {
        /* wraps in 32 bits, as the original's shl and add */
        const uint32_t sector = (y << 6) + x;
        uint8_t sectorRecord[0x2A];
        __builtin_memcpy(sectorRecord, &game::map::MapSector::Record(sector), sizeof(sectorRecord));
        __builtin_memcpy(histogramDwords, sectorRecord, 16);
        for (uint32_t i = 0; i < 7; ++i)
            buckets[i] = sectorRecord[0x20 + i];
        return true;
    }

    if (level == 0x20 || level == 0x40) {
        for (uint32_t i = 0; i < 4; ++i)
            histogramDwords[i] = 0;
        if (level == 0x20)
            leafCount = NonNullChildCount();
        for (int32_t j = 0; j < total; ++j) {
            const uint32_t childAddress = Child(j);
            if (childAddress == 0)
                continue;
            const CEcoTreeNode *child = reinterpret_cast<const CEcoTreeNode *>(static_cast<uintptr_t>(childAddress));
            for (int32_t k = 0; k < 8; ++k)
                histogram[k] = static_cast<uint16_t>(histogram[k] + child->HistogramWord(k));
            if (level == 0x40)
                leafCount += child->LeafCount();
        }
    }
    return true;
}

/* 0x4FDED0 (thiscall, no arguments; ret 0) */
uint32_t game::ecosector::CEcoTreeNode::LeafCount() const
{
    return leafCount;
}

uint32_t CC_THISCALL S4R_CEcoTreeNode_LeafCount(const game::ecosector::CEcoTreeNode *self)
{
    const uint32_t result = self->LeafCount();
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

void CC_THISCALL S4R_CEcoTreeNode_ReadKey(const game::ecosector::CEcoTreeNode *self, uint32_t *outX, uint32_t *outY)
{
    self->ReadKey(outX, outY);
}

int32_t CC_THISCALL S4R_CEcoTreeNode_FindChild(const game::ecosector::CEcoTreeNode *self, uint32_t childX, uint32_t childY)
{
    return self->FindChild(childX, childY);
}

uint16_t CC_THISCALL S4R_CEcoTreeNode_HistogramWord(const game::ecosector::CEcoTreeNode *self, int32_t index)
{
    const uint16_t result = self->HistogramWord(index);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_CEcoTreeNode_Aggregate(game::ecosector::CEcoTreeNode *self)
{
    const bool result = self->Aggregate();
    S4R_NO_TAIL_JUMP();
    return result;
}
