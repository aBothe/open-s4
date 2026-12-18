/* game/ecosector/CEcoTreeNode.hpp - CEcoTreeNode: a node with four child pointers (a dword array at +0x4C), read by the helpers
   0x4FDE80 (ChildCount, always 4), 0x4FDEE0 (Child(index), 0 when out of range) and 0x4FDE90 (NonNullChildCount). Its first
   two dwords are a key pair (0x4FD9D0 reads them, 0x4FDF60 searches the children by them). The type name and the rest of the
   node are provisional: bytes +0x08..+0x4B and +0x50 onward are not known. Namespace game::ecosector. */
#ifndef S4R_CECOTREENODE_HPP
#define S4R_CECOTREENODE_HPP

#include "msvc6.h"

namespace game::ecosector {

struct CEcoTreeNode {
    static uint32_t ChildCount();                      /* 0x4FDE80 (ret 0): always 4 */
    uint32_t Child(int32_t index) const;               /* 0x4FDEE0 (thiscall, ret 4): children[index], 0 when index is out of 0..ChildCount() */
    uint32_t NonNullChildCount() const;               /* 0x4FDE90 (thiscall, ret 0): how many of the children are non-null */
    int32_t FirstNullChildIndex() const;              /* 0x4FDFD0 (thiscall, ret 0): index of the first child that is 0, -1 when none */
    void ReadKey(uint32_t *a, uint32_t *b) const;     /* 0x4FD9D0 (thiscall, two arguments, ret 8): stores key0 and key1 through the two out pointers */
    int32_t FindChild(uint32_t a, uint32_t b) const;  /* 0x4FDF60 (thiscall, two arguments, ret 8): index of the first non-null child whose key equals (a, b); -1 when none */

    uint32_t key0;                                     /* +0x00: first dword of the key pair; meaning not known */
    uint32_t key1;                                     /* +0x04: second dword of the key pair; meaning not known */
    uint8_t unknown08[0x44];                           /* +0x08..+0x4B: not known */
    uint32_t children[4];                              /* +0x4C: the four child pointers */
};

static_assert(offsetof(CEcoTreeNode, key0) == 0x00, "CEcoTreeNode::key0");
static_assert(offsetof(CEcoTreeNode, key1) == 0x04, "CEcoTreeNode::key1");
static_assert(offsetof(CEcoTreeNode, children) == 0x4C, "CEcoTreeNode::children");

} /* namespace game::ecosector */

uint32_t CC_THISCALL S4R_CEcoTreeNode_ChildCount(const game::ecosector::CEcoTreeNode *self);
uint32_t CC_THISCALL S4R_CEcoTreeNode_Child(const game::ecosector::CEcoTreeNode *self, int32_t index);
uint32_t CC_THISCALL S4R_CEcoTreeNode_NonNullChildCount(const game::ecosector::CEcoTreeNode *self);
int32_t CC_THISCALL S4R_CEcoTreeNode_FirstNullChildIndex(const game::ecosector::CEcoTreeNode *self);
void CC_THISCALL S4R_CEcoTreeNode_ReadKey(const game::ecosector::CEcoTreeNode *self, uint32_t *a, uint32_t *b);
int32_t CC_THISCALL S4R_CEcoTreeNode_FindChild(const game::ecosector::CEcoTreeNode *self, uint32_t a, uint32_t b);

#endif
