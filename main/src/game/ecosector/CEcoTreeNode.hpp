/* A node of a quadtree over the map's sectors. The type name is a guess; the byte +0x3C (the level store of Construct, dead)
   and +0x60..+0x67 are not known, and the meaning of arg08 is not known. The leaf's candidate vector sits at +0x40..+0x48. */
#ifndef S4R_CECOTREENODE_HPP
#define S4R_CECOTREENODE_HPP

#include "msvc6.h"

namespace game::ecosector {

struct CEcoSiteCandidate;
struct CEcoSiteCandidateList;

struct CEcoTreeNode {
    static uint32_t ChildCount();  /* 0x4FDE80 (ret 0) */
    uint32_t Child(int32_t index) const;  /* 0x4FDEE0 (thiscall, ret 4): 0 when the index is out of range */
    uint32_t NonNullChildCount() const;  /* 0x4FDE90 (thiscall, ret 0) */
    int32_t FirstNullChildIndex() const;  /* 0x4FDFD0 (thiscall, ret 0): -1 when none */
    uint32_t LeafCount() const;  /* 0x4FDED0 (thiscall, ret 0) */
    void ReadKey(uint32_t *outX, uint32_t *outY) const;  /* 0x4FD9D0 (thiscall, two arguments, ret 8) */
    /* 0x4FDF60 (thiscall, two arguments, ret 8): -1 when none */
    int32_t FindChild(uint32_t childX, uint32_t childY) const;
    /* 0x4FDF10 (thiscall, one stack argument: the index; ret 4; returns al): destroys and frees the child; false when
       there is none */
    bool RemoveChild(int32_t index);
    /* 0x4FD920 (thiscall, no arguments; ret 0): frees candidateBegin even when it is zero. The original's SEH frame only
       unwinds and is not reproduced. */
    void Destroy();
    /* 0x4FD8E0 (thiscall, four stack arguments: level, second, x, y; ret 0x10; returns this) */
    CEcoTreeNode *Construct(uint32_t nodeLevel, uint32_t second, uint32_t nodeX, uint32_t nodeY);
    /* 0x4FE670 (thiscall with the list as ecx, two stack arguments: target and the node; ret 8; the list is not read): a member of the pointer list in the original */
    bool RemoveFromSubtree(uint32_t target);
    /* 0x4FDB50 (thiscall, one stack argument: the index; ret 4): bug of the original kept: it indexes by index >> 4, so
       the indices 0..7 all read histogram[0] */
    uint16_t HistogramWord(int32_t index) const;
    /* 0x4FDA00 (thiscall, no arguments; ret 0; returns true, al = 1, always): rebuilds the values of the subtree from
       the map sectors. The name is a guess. */
    bool Aggregate();
    /* 0x4FDB80 (thiscall, three stack arguments: siteX, siteY, candidates; ret 0xC; returns al). A leaf (level 0x10) appends
       every candidate of the list to its own candidate vector. Above a leaf, the child that holds (siteX, siteY) gets the
       candidates; a child is created when none holds it. Both paths call Aggregate() on this node. */
    bool AddSiteCandidates(int32_t siteX, int32_t siteY, game::ecosector::CEcoSiteCandidateList *candidates);

    uint32_t x;
    uint32_t y;
    uint32_t arg08;                                    /* meaning not known */
    uint32_t level;                                    /* 0x10 (a leaf: one sector), 0x20 or 0x40 */
    uint32_t buckets[7];
    union {
        uint32_t histogramDwords[4];  /* the sector's words in a leaf; above, each is the sum of the children's word 0 */
        uint16_t histogram[8];
    };
    uint32_t unknown3C;
    CEcoSiteCandidate *candidateBegin;                 /* +0x40: the leaf's candidate vector (8-byte items), begin */
    CEcoSiteCandidate *candidateEnd;                   /* +0x44: end */
    CEcoSiteCandidate *candidateStorageEnd;            /* +0x48: end of the storage */
    uint32_t children[4];
    uint32_t leafCount;
    uint8_t unknown60[0x08];
};

static_assert(sizeof(CEcoTreeNode) == 0x68, "CEcoTreeNode size");
static_assert(offsetof(CEcoTreeNode, arg08) == 0x08, "CEcoTreeNode::arg08");
static_assert(offsetof(CEcoTreeNode, level) == 0x0C, "CEcoTreeNode::level");
static_assert(offsetof(CEcoTreeNode, x) == 0x00, "CEcoTreeNode::x");
static_assert(offsetof(CEcoTreeNode, y) == 0x04, "CEcoTreeNode::y");
static_assert(offsetof(CEcoTreeNode, candidateBegin) == 0x40, "CEcoTreeNode::candidateBegin");
static_assert(offsetof(CEcoTreeNode, candidateEnd) == 0x44, "CEcoTreeNode::candidateEnd");
static_assert(offsetof(CEcoTreeNode, candidateStorageEnd) == 0x48, "CEcoTreeNode::candidateStorageEnd");
static_assert(offsetof(CEcoTreeNode, children) == 0x4C, "CEcoTreeNode::children");
static_assert(offsetof(CEcoTreeNode, leafCount) == 0x5C, "CEcoTreeNode::leafCount");
static_assert(offsetof(CEcoTreeNode, histogram) == 0x2C, "CEcoTreeNode::histogram");
static_assert(offsetof(CEcoTreeNode, buckets) == 0x10, "CEcoTreeNode::buckets");

} /* namespace game::ecosector */

uint32_t CC_THISCALL S4R_CEcoTreeNode_ChildCount(const game::ecosector::CEcoTreeNode *self);
uint32_t CC_THISCALL S4R_CEcoTreeNode_Child(const game::ecosector::CEcoTreeNode *self, int32_t index);
uint32_t CC_THISCALL S4R_CEcoTreeNode_NonNullChildCount(const game::ecosector::CEcoTreeNode *self);
int32_t CC_THISCALL S4R_CEcoTreeNode_FirstNullChildIndex(const game::ecosector::CEcoTreeNode *self);
void CC_THISCALL S4R_CEcoTreeNode_ReadKey(const game::ecosector::CEcoTreeNode *self, uint32_t *outX, uint32_t *outY);
int32_t CC_THISCALL S4R_CEcoTreeNode_FindChild(const game::ecosector::CEcoTreeNode *self, uint32_t childX, uint32_t childY);
uint32_t CC_THISCALL S4R_CEcoTreeNode_LeafCount(const game::ecosector::CEcoTreeNode *self); /* 0x4FDED0 (ret 0) */
void CC_THISCALL S4R_CEcoTreeNode_Destroy(game::ecosector::CEcoTreeNode *self); /* 0x4FD920 (ret 0) */
/* 0x4FDF10 (ret 4) */
bool CC_THISCALL S4R_CEcoTreeNode_RemoveChild(game::ecosector::CEcoTreeNode *self, int32_t index);
/* 0x4FD8E0 (thiscall, ret 0x10) */
game::ecosector::CEcoTreeNode *CC_THISCALL S4R_CEcoTreeNode_Construct(game::ecosector::CEcoTreeNode *self, uint32_t nodeLevel, uint32_t second, uint32_t nodeX, uint32_t nodeY);
/* 0x4FDB50 (thiscall, ret 4) */
uint16_t CC_THISCALL S4R_CEcoTreeNode_HistogramWord(const game::ecosector::CEcoTreeNode *self, int32_t index);
/* 0x4FDA00 (thiscall, ret 0; returns al = 1) */
bool CC_THISCALL S4R_CEcoTreeNode_Aggregate(game::ecosector::CEcoTreeNode *self);
/* 0x4FDB80 (thiscall, three stack arguments; ret 0xC; returns al) */
bool CC_THISCALL S4R_CEcoTreeNode_AddSiteCandidates(game::ecosector::CEcoTreeNode *self, int32_t siteX, int32_t siteY, game::ecosector::CEcoSiteCandidateList *candidates);

#endif
