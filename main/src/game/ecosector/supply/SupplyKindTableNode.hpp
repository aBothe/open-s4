/* game/ecosector/supply/SupplyKindTableNode.hpp - SupplyKindTableNode: a tree node of CSupplyKindTable (0x24 bytes, VC6 _Tree) */
#ifndef S4R_GAME_ECOSECTOR_SUPPLYKINDTABLENODE_HPP
#define S4R_GAME_ECOSECTOR_SUPPLYKINDTABLENODE_HPP

#include <stddef.h>
#include "game/ecosector/supply/SupplyKindTableEntry.hpp"

namespace game::ecosector::supply {

struct SupplyKindTableNode {
    SupplyKindTableNode  *left;     /* +0x00 */
    SupplyKindTableNode  *parent;   /* +0x04 */
    SupplyKindTableNode  *right;    /* +0x08 */
    SupplyKindTableEntry  value;    /* +0x0C: the key at +0x0C, the inner map at +0x10 */
    int                   color;    /* +0x20: 1 black, 0 red */
};

static_assert(sizeof(SupplyKindTableNode) == 0x24, "SupplyKindTableNode is 0x24 bytes");
static_assert(offsetof(SupplyKindTableNode, value) == 0x0C, "SupplyKindTableNode::value");
static_assert(offsetof(SupplyKindTableNode, color) == 0x20, "SupplyKindTableNode::color");

}

#endif
