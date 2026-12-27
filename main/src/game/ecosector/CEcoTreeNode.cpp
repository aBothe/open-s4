#include "game/ecosector/CEcoTreeNode.hpp"
#include "game/ecosector/CEcoSiteCandidate.hpp"
#include "game/ecosector/CEcoSiteCandidateList.hpp"
#include "game/map/MapSector.hpp"
#include "msvc6_runtime.hpp"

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
    msvc6::OperatorDelete(candidateBegin);
    candidateBegin = nullptr;
    candidateEnd = nullptr;
    candidateStorageEnd = nullptr;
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

namespace {

/* 0x4FC190 (the size of an 8-byte-item vector): (end - begin) >> 3, signed; 0 when begin is null */
int32_t CandidateCountBetween(const CEcoSiteCandidate *begin, const CEcoSiteCandidate *end)
{
    if (begin == nullptr)
        return 0;
    return static_cast<int32_t>(reinterpret_cast<uintptr_t>(end) - reinterpret_cast<uintptr_t>(begin)) >> 3;
}

/* the free items between end and storageEnd: (storageEnd - end) >> 3, signed (the test of 0x4FDBE1) */
int32_t CandidateRoomBetween(const CEcoSiteCandidate *end, const CEcoSiteCandidate *storageEnd)
{
    return static_cast<int32_t>(reinterpret_cast<uintptr_t>(storageEnd) - reinterpret_cast<uintptr_t>(end)) >> 3;
}

/* 0x4FC200 (ret 0xC; arguments first, last, dest): copies [first, last) to dest. A null dest is skipped, the pointer still
   advances. Returns dest after the last item. */
CEcoSiteCandidate *CopyCandidates(const CEcoSiteCandidate *first, const CEcoSiteCandidate *last, CEcoSiteCandidate *dest)
{
    for (; first != last; ++first, ++dest) {
        if (dest != nullptr)
            *dest = *first;
    }
    return dest;
}

/* 0x4FE010 (ret 0xC; arguments dest, count, value): count copies of *value from dest on. A null dest is skipped. */
void FillCandidates(CEcoSiteCandidate *dest, uint32_t count, const CEcoSiteCandidate *value)
{
    for (; count != 0; --count, ++dest) {
        if (dest != nullptr)
            *dest = *value;
    }
}

} /* namespace */

/* 0x4FDB80 (thiscall, three stack arguments: siteX, siteY, candidates; ret 0xC; returns al).
   The original's SEH frame has trylevel -1 for the whole function (no write to its state slot) and an unwind map with one entry
   and no action, so nothing is cleaned up on an exception and the exception passes through; the frame is not reproduced.
   The original keeps the leaf's loop index in the siteX slot and a temporary in the siteY slot; neither is read as a site
   coordinate, so they are locals here. */
bool CEcoTreeNode::AddSiteCandidates(int32_t siteX, int32_t siteY, CEcoSiteCandidateList *candidates)
{
    if (level == 0x10u) {
        /* leaf (one sector): each candidate of the list is appended to the leaf's own vector. The node's x and y are not
           read, and the result is always false (al = 0). */
        for (uint32_t index = 0;; ++index) {
            if (candidates->begin == nullptr)
                return false;
            if (static_cast<uint32_t>(CandidateCountBetween(candidates->begin, candidates->end)) <= index)
                return false;
            const CEcoSiteCandidate *const element = candidates->begin + index;
            if (static_cast<uint32_t>(CandidateRoomBetween(candidateEnd, candidateStorageEnd)) >= 1u) {
                /* room for one more: the insert at the end is one item written at end, then end moves on
                   (the original's third insert branch, for a position before end, cannot run: the position is end) */
                FillCandidates(candidateEnd, 1u, element);
                candidateEnd += 1;
                continue;
            }

            /* grow: the new size is the old size plus max(old size, 1). The old items are copied to the new storage, the new
               item follows them, and the old storage is freed. The original's copy of the empty tail [end, end) and its
               destroy of the old items (0x4FC1F0 is a bare ret 8 for these 8-byte items) do nothing and are not kept. */
            const int32_t oldCount = CandidateCountBetween(candidateBegin, candidateEnd);
            const int32_t extraCount = static_cast<uint32_t>(oldCount) > 1u ? oldCount : 1;
            const int32_t storageCount = oldCount + extraCount;
            const uint32_t allocatedCount = storageCount < 0 ? 0u : static_cast<uint32_t>(storageCount);
            CEcoSiteCandidate *const oldBegin = candidateBegin;
            CEcoSiteCandidate *const oldEnd = candidateEnd;
            CEcoSiteCandidate *const newBegin = static_cast<CEcoSiteCandidate *>(
                msvc6::OperatorNew(allocatedCount * static_cast<uint32_t>(sizeof(CEcoSiteCandidate))));
            CEcoSiteCandidate *const newEnd = CopyCandidates(oldBegin, oldEnd, newBegin);
            FillCandidates(newEnd, 1u, element);
            msvc6::OperatorDelete(oldBegin);
            candidateBegin = newBegin;
            candidateEnd = newBegin + (oldCount + 1);
            candidateStorageEnd = newBegin + storageCount;
        }
    }

    /* above a leaf: the key compared with this node, and the key of the child that holds the site. Level 0x20 scales the
       site by one, level 0x40 by two (the child key by one). Any other level compares and looks up (siteX, siteX): a bug of the
       original kept. */
    int32_t compareX = siteX;
    int32_t compareY = siteY;
    int32_t childX = siteX;
    int32_t childY = siteY;
    if (level == 0x20u) {
        compareX = siteX >> 1;
        compareY = siteY >> 1;
    } else if (level == 0x40u) {
        compareX = siteX >> 2;
        compareY = siteY >> 2;
        childX = siteX >> 1;
        childY = siteY >> 1;
    } else {
        compareY = siteX;
        childY = siteX;
    }
    /* 0x4FDD93..0x4FDD9E: rejected only when both keys differ; one matching key is enough */
    if (static_cast<int32_t>(x) != compareX && static_cast<int32_t>(y) != compareY)
        return false;

    const int32_t childIndex = FindChild(static_cast<uint32_t>(childX), static_cast<uint32_t>(childY));
    if (childIndex != -1) {
        /* a child holds the site: it gets the candidates (its result is returned); a null child faults as in the original */
        CEcoTreeNode *const child = reinterpret_cast<CEcoTreeNode *>(static_cast<uintptr_t>(Child(childIndex)));
        const bool result = child->AddSiteCandidates(siteX, siteY, candidates);
        Aggregate();
        return result;
    }

    const int32_t emptyIndex = FirstNullChildIndex();
    if (emptyIndex == -1)
        return false;
    CEcoTreeNode *created = static_cast<CEcoTreeNode *>(msvc6::OperatorNew(sizeof(CEcoTreeNode)));
    if (created != nullptr) {
        created = created->Construct(static_cast<uint32_t>(static_cast<int32_t>(level) >> 1), arg08,
                                     static_cast<uint32_t>(childX), static_cast<uint32_t>(childY));
    }
    children[emptyIndex] = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(created));
    /* the new child gets the candidates; its result is ignored and true is returned */
    reinterpret_cast<CEcoTreeNode *>(static_cast<uintptr_t>(Child(emptyIndex)))->AddSiteCandidates(siteX, siteY, candidates);
    Aggregate();
    return true;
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

/* 0x4FDB80 (thiscall, three stack arguments; ret 0xC; returns al) */
bool CC_THISCALL S4R_CEcoTreeNode_AddSiteCandidates(game::ecosector::CEcoTreeNode *self, int32_t siteX, int32_t siteY, game::ecosector::CEcoSiteCandidateList *candidates)
{
    const bool result = self->AddSiteCandidates(siteX, siteY, candidates);
    S4R_NO_TAIL_JUMP();
    return result;
}
