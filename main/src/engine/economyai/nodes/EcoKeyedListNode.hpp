/*
 * EcoKeyedListNode.hpp - an EcoListNode of EconomyAI.dll (DLL table 0x198160F8) that owns an EcoKeyNode copy at +0x0C, a
 * stored int at +0x10 and an EcoNodeList at +0x14. The class name and the names of the two owned parts are guesses from the
 * constructor (0x19802560) and the destructor (0x198024F0).
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOKEYEDLISTNODE_HPP
#define S4R_ENGINE_ECONOMYAI_ECOKEYEDLISTNODE_HPP

#include <stddef.h>
#include <stdint.h>
#include "engine/economyai/nodes/EcoKeyNode.hpp"
#include "engine/economyai/nodes/EcoListNode.hpp"
#include "engine/economyai/nodes/EcoNodeList.hpp"

namespace engine::economyai {

class EcoKeyedListNode final : public EcoListNode {
public:
    /* 0x19802560 (thiscall, two stack arguments; ret 8): the key node is a copy of keySource (null when its allocation
     * fails), the list a new EcoNodeList (null when its allocation fails) */
    EcoKeyedListNode(int32_t storedValue, const EcoKeyNode *keySource);
    /* 0x198024D0 / 0x198024F0: clears and frees the list, then deletes the key node */
    ~EcoKeyedListNode() override;

    /* 0x19802680 (thiscall, one argument: node; ret 4; the result of EcoNodeList::Append) */
    int32_t AppendNode(EcoListNode *node);

    EcoKeyNode *keyNode;     /* +0x0C */
    int32_t storedValue;     /* +0x10: the first argument of the constructor; meaning not known */
    EcoNodeList *list;       /* +0x14 */
};

static_assert(offsetof(EcoKeyedListNode, keyNode) == 0x0C, "EcoKeyedListNode::keyNode");
static_assert(offsetof(EcoKeyedListNode, storedValue) == 0x10, "EcoKeyedListNode::storedValue");
static_assert(offsetof(EcoKeyedListNode, list) == 0x14, "EcoKeyedListNode::list");
static_assert(sizeof(EcoKeyedListNode) == 0x18, "EcoKeyedListNode size");

} /* namespace engine::economyai */

#endif
