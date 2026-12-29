/* game/ecosector/supply/SupplyKindNode.hpp - SupplyKindNode: a tree node of CSupplyKindMap (0x18 bytes, VC6 _Tree) */
#ifndef S4R_GAME_ECOSECTOR_SUPPLYKINDNODE_HPP
#define S4R_GAME_ECOSECTOR_SUPPLYKINDNODE_HPP

#include <stddef.h>
#include "game/ecosector/supply/SupplyKindEntry.hpp"

namespace game::ecosector::supply {

struct SupplyKindNode {
    SupplyKindNode  *left;     /* +0x00 */
    SupplyKindNode  *parent;   /* +0x04 */
    SupplyKindNode  *right;    /* +0x08 */
    SupplyKindEntry  value;    /* +0x0C: no padding before the pair, unlike msvc6::TreeNode */
    int              color;    /* +0x14: 1 black, 0 red */
};

static_assert(sizeof(SupplyKindNode) == 0x18, "SupplyKindNode is 0x18 bytes");
static_assert(offsetof(SupplyKindNode, value) == 0x0C, "SupplyKindNode::value");
static_assert(offsetof(SupplyKindNode, color) == 0x14, "SupplyKindNode::color");

}

#endif
