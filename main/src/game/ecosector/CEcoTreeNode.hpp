/* game/ecosector/CEcoTreeNode.hpp - CEcoTreeNode: a node with four child pointers (a dword array at +0x4C), read by the helpers
   0x4FDE80 (ChildCount, always 4), 0x4FDEE0 (Child(index), 0 when out of range) and 0x4FDE90 (NonNullChildCount). The type
   name and the rest of the node are provisional: bytes +0x00..+0x4B and +0x5C onward are not known. Namespace game::ecosector. */
#ifndef S4R_CECOTREENODE_HPP
#define S4R_CECOTREENODE_HPP

#include "msvc6.h"

namespace game::ecosector {

struct CEcoTreeNode {
    static uint32_t ChildCount();                      /* 0x4FDE80 (ret 0): always 4 */
    uint32_t Child(int32_t index) const;               /* 0x4FDEE0 (thiscall, ret 4): children[index], 0 when index is out of 0..ChildCount() */
    uint32_t NonNullChildCount() const;               /* 0x4FDE90 (thiscall, ret 0): how many of the children are non-null */

    uint8_t unknown00[0x4C];                           /* +0x00..+0x4B: not known */
    uint32_t children[4];                              /* +0x4C: the four child pointers */
};

static_assert(offsetof(CEcoTreeNode, children) == 0x4C, "CEcoTreeNode::children");

} /* namespace game::ecosector */

uint32_t CC_THISCALL S4R_CEcoTreeNode_ChildCount(const game::ecosector::CEcoTreeNode *self);
uint32_t CC_THISCALL S4R_CEcoTreeNode_Child(const game::ecosector::CEcoTreeNode *self, int32_t index);
uint32_t CC_THISCALL S4R_CEcoTreeNode_NonNullChildCount(const game::ecosector::CEcoTreeNode *self);

#endif
