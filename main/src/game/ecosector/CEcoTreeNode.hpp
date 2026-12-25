/* game/ecosector/CEcoTreeNode.hpp - CEcoTreeNode: a node with four child pointers (a dword array at +0x4C), read by the helpers
   0x4FDE80 (ChildCount, always 4), 0x4FDEE0 (Child(index), 0 when out of range) and 0x4FDE90 (NonNullChildCount). Its first
   two dwords are a key pair (0x4FD9D0 reads them, 0x4FDF60 searches the children by them). The node's destructor (Destroy,
   0x4FD920) frees the block at +0x40. The type name and the rest of the node are provisional: bytes +0x08..+0x3F and +0x50
   onward are not known. Namespace game::ecosector. */
#ifndef S4R_CECOTREENODE_HPP
#define S4R_CECOTREENODE_HPP

#include "msvc6.h"

namespace game::ecosector {

struct CEcoTreeNode {
    static uint32_t ChildCount();                      /* 0x4FDE80 (ret 0): always 4 */
    uint32_t Child(int32_t index) const;               /* 0x4FDEE0 (thiscall, ret 4): children[index], 0 when index is out of 0..ChildCount() */
    uint32_t NonNullChildCount() const;               /* 0x4FDE90 (thiscall, ret 0): how many of the children are non-null */
    int32_t FirstNullChildIndex() const;              /* 0x4FDFD0 (thiscall, ret 0): index of the first child that is 0, -1 when none */
    uint32_t Unknown5C() const;                       /* 0x4FDED0 (thiscall, ret 0): the dword at +0x5C (CountByKind kind 0x10 sums it) */
    void ReadKey(uint32_t *a, uint32_t *b) const;     /* 0x4FD9D0 (thiscall, two arguments, ret 8): stores key0 and key1 through the two out pointers */
    int32_t FindChild(uint32_t a, uint32_t b) const;  /* 0x4FDF60 (thiscall, two arguments, ret 8): index of the first non-null child whose key equals (a, b); -1 when none */
    /* 0x4FDF10 (thiscall, one stack argument: the index; ret 4; returns al): when Child(index) is zero, false and nothing else. Otherwise
       the child is destroyed (Destroy), its block is freed with the cdecl delete (0x5AFEF6), the slot is zeroed and true is returned. */
    bool RemoveChild(int32_t index);
    /* 0x4FD920 (thiscall, no arguments; ret 0): the node's destructor. Each child that is not null is removed by RemoveChild. Then the
       block at +0x40 is freed with the cdecl delete (0x5AFEF6), even when it is zero, and +0x40, +0x44 and +0x48 are zeroed. The
       original's SEH frame only unwinds and is not reproduced. */
    void Destroy();
    /* 0x4FD8E0 (thiscall, four stack arguments a1, a2, a3, a4; ret 0x10; returns this): the constructor. The 0x68 bytes are zeroed,
       then key0 = a3, key1 = a4, arg08 = a2 and arg0C = a1 (as dwords). The two callers allocate 0x68 bytes first. */
    CEcoTreeNode *Construct(uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4);
    /* 0x4FE670 (thiscall with the list as ecx, two stack arguments: target and the node; ret 8; the list is not read). The
       original's search, as a member of the node: when a child equals target, that child is removed by 0x4FDF10 and true is
       returned; otherwise each non-null child is searched in turn the same way (recursion), and the first true ends it. Returns
       false when target is not found below this node. The thunk for the original convention is in CEcoPointerList.cpp. */
    bool RemoveFromSubtree(uint32_t target);
    /* 0x4FDB50 (thiscall, one stack argument: the index; ret 4): the word at 0x2C + 2 * (index >> 4) (arithmetic shift, as the
       original), zero-extended. The callers pass 0..7, so the word is always words2C[0]. */
    uint16_t Word2C(int32_t index) const;
    /* 0x4FDA00 (thiscall, no arguments; ret 0; returns true, al = 1, always). Name is a guess (a bottom-up aggregate). Every non-null
       child gets the same call first (recursion). Then unknown5C is zeroed and the kind at +0x0C decides: 0x10 copies the 42-byte cell
       record of cell = (key1 << 6) + key0 (MapSector::Record) into field2C (its first 16 bytes) and field10[i] (its byte 32 + i, i 0..6);
       0x20 or 0x40 zeroes field2C, sums the children's Word2C(k) into words2C[k] (k 0..7) for each non-null child, and sets unknown5C to
       NonNullChildCount() (0x20) or adds the children's Unknown5C() (0x40). Other kinds change nothing more. */
    bool Aggregate();

    uint32_t key0;                                     /* +0x00: first dword of the key pair; meaning not known */
    uint32_t key1;                                     /* +0x04: second dword of the key pair; meaning not known */
    uint32_t arg08;                                    /* +0x08: the second constructor argument (0x4FD8E0 stores it); meaning not known */
    uint32_t arg0C;                                    /* +0x0C: the first constructor argument as a dword (0x4FD8E0 stores it); meaning not known */
    uint32_t field10[7];                               /* +0x10..+0x2B: seven dwords; Aggregate (kind 0x10) stores the bytes 32..38 of a cell record */
    union {
        uint32_t field2C[4];                           /* +0x2C..+0x3B: the first 16 bytes of a cell record (kind 0x10) or zeroed (kinds 0x20, 0x40) */
        uint16_t words2C[8];                           /* the same 16 bytes as words: the sums of the children's Word2C (kinds 0x20, 0x40) */
    };
    uint32_t unknown3C;                                /* +0x3C..+0x3F: not known */
    uint32_t buffer40;                                 /* +0x40: a block freed by Destroy (the name is not known) */
    uint32_t unknown44;                                /* +0x44: zeroed by Destroy */
    uint32_t unknown48;                                /* +0x48: zeroed by Destroy */
    uint32_t children[4];                              /* +0x4C: the four child pointers */
    uint32_t unknown5C;                                /* +0x5C: read by 0x4FDED0 (Unknown5C); meaning not known */
    uint8_t unknown60[0x08];                           /* +0x60..+0x67: not known */
};

static_assert(sizeof(CEcoTreeNode) == 0x68, "CEcoTreeNode size");
static_assert(offsetof(CEcoTreeNode, arg08) == 0x08, "CEcoTreeNode::arg08");
static_assert(offsetof(CEcoTreeNode, arg0C) == 0x0C, "CEcoTreeNode::arg0C");
static_assert(offsetof(CEcoTreeNode, key0) == 0x00, "CEcoTreeNode::key0");
static_assert(offsetof(CEcoTreeNode, key1) == 0x04, "CEcoTreeNode::key1");
static_assert(offsetof(CEcoTreeNode, buffer40) == 0x40, "CEcoTreeNode::buffer40");
static_assert(offsetof(CEcoTreeNode, children) == 0x4C, "CEcoTreeNode::children");
static_assert(offsetof(CEcoTreeNode, unknown5C) == 0x5C, "CEcoTreeNode::unknown5C");
static_assert(offsetof(CEcoTreeNode, words2C) == 0x2C, "CEcoTreeNode::words2C");
static_assert(offsetof(CEcoTreeNode, field10) == 0x10, "CEcoTreeNode::field10");

} /* namespace game::ecosector */

uint32_t CC_THISCALL S4R_CEcoTreeNode_ChildCount(const game::ecosector::CEcoTreeNode *self);
uint32_t CC_THISCALL S4R_CEcoTreeNode_Child(const game::ecosector::CEcoTreeNode *self, int32_t index);
uint32_t CC_THISCALL S4R_CEcoTreeNode_NonNullChildCount(const game::ecosector::CEcoTreeNode *self);
int32_t CC_THISCALL S4R_CEcoTreeNode_FirstNullChildIndex(const game::ecosector::CEcoTreeNode *self);
void CC_THISCALL S4R_CEcoTreeNode_ReadKey(const game::ecosector::CEcoTreeNode *self, uint32_t *a, uint32_t *b);
int32_t CC_THISCALL S4R_CEcoTreeNode_FindChild(const game::ecosector::CEcoTreeNode *self, uint32_t a, uint32_t b);
uint32_t CC_THISCALL S4R_CEcoTreeNode_Unknown5C(const game::ecosector::CEcoTreeNode *self); /* 0x4FDED0 (ret 0) */
void CC_THISCALL S4R_CEcoTreeNode_Destroy(game::ecosector::CEcoTreeNode *self); /* 0x4FD920 (ret 0) */
bool CC_THISCALL S4R_CEcoTreeNode_RemoveChild(game::ecosector::CEcoTreeNode *self, int32_t index); /* 0x4FDF10 (ret 4) */
game::ecosector::CEcoTreeNode *CC_THISCALL S4R_CEcoTreeNode_Construct_4FD8E0(game::ecosector::CEcoTreeNode *self, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4); /* 0x4FD8E0 (thiscall, ret 0x10) */
uint16_t CC_THISCALL S4R_CEcoTreeNode_Word2C(const game::ecosector::CEcoTreeNode *self, int32_t index); /* 0x4FDB50 (thiscall, ret 4) */
bool CC_THISCALL S4R_CEcoTreeNode_Aggregate(game::ecosector::CEcoTreeNode *self); /* 0x4FDA00 (thiscall, ret 0; returns al = 1) */

#endif
