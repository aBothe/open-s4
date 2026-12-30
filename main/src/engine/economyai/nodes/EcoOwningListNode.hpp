/*
 * EcoOwningListNode.hpp - an EcoListNode of EconomyAI.dll that owns an EcoNodeList at +0x0C (DLL table 0x19816108). The class
 * name is a guess from its constructor, destructor and the list calls it forwards (0x19802A80, 0x19802AF0, 0x19802B10,
 * 0x19802B70..0x19802B90). 0x19802430 has the same body as the list count 0x19802B70.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOOWNINGLISTNODE_HPP
#define S4R_ENGINE_ECONOMYAI_ECOOWNINGLISTNODE_HPP

#include <stddef.h>
#include <stdint.h>
#include "engine/economyai/nodes/EcoListNode.hpp"
#include "engine/economyai/nodes/EcoNodeList.hpp"

namespace engine::economyai {

class EcoOwningListNode : public EcoListNode {
public:
    /* 0x19802A80 (thiscall, ret 0): a new EcoNodeList (null when the allocation fails) */
    EcoOwningListNode();
    /* 0x19802AF0 / 0x19802B10: clears and frees the list when it exists */
    ~EcoOwningListNode() override;

    /* 0x19802B70 (thiscall, ret 0) */
    int32_t ListCount() const;

    /* 0x19802B80 (thiscall, one argument: index; ret 4) */
    EcoListNode *FindListNodeByIndex(int32_t index) const;

    /* 0x19802B90 (thiscall, one argument: node; ret 4; the result of EcoNodeList::Append) */
    int32_t AppendListNode(EcoListNode *node);

    /* 0x19802440 (thiscall, two stack arguments; ret 8; the result of EcoNodeList::Append): appends a new EcoPartHolderNode
     * (first, the words at second); null is appended when the allocation fails */
    int32_t AppendRecord(uint32_t first, uint32_t second);

    EcoNodeList *list; /* +0x0C: the owned list; null when its allocation failed */
};

static_assert(offsetof(EcoOwningListNode, list) == 0x0C, "EcoOwningListNode::list");
static_assert(sizeof(EcoOwningListNode) == 0x10, "EcoOwningListNode size");

} /* namespace engine::economyai */

#endif
