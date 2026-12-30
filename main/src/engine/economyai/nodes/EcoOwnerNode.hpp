/*
 * EcoOwnerNode.hpp - a list node of EconomyAI.dll that owns a node (+0x10) and a candidate entry (+0x14) (DLL table
 * 0x198160D8, derived from EcoListNode). The class name is a guess from the destructor, which deletes both owned objects.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOOWNERNODE_HPP
#define S4R_ENGINE_ECONOMYAI_ECOOWNERNODE_HPP

#include <stddef.h>
#include <stdint.h>
#include "engine/economyai/nodes/EcoListNode.hpp"
#include "engine/economyai/planning/EcoCandidateEntry.hpp"

namespace engine {
namespace economyai {

class EcoOwnerNode final : public EcoListNode {
public:
    /* 0x198020E0 (thiscall, three stack arguments; ret 0xC) */
    EcoOwnerNode(int32_t value, EcoListNode *ownedNode, EcoCandidateEntry *entry)
        : value0C(value), ownedNode(ownedNode), entry(entry)
    {
    }
    /* 0x19802040 / 0x19802060: deletes the owned node, then the entry (whose destructor body 0x19802130 is empty) */
    ~EcoOwnerNode() override;

    int32_t value0C;           /* +0x0C: the first argument of the constructor */
    EcoListNode *ownedNode;    /* +0x10 */
    EcoCandidateEntry *entry;  /* +0x14 */
};

static_assert(offsetof(EcoOwnerNode, value0C) == 0x0C, "EcoOwnerNode::value0C");
static_assert(offsetof(EcoOwnerNode, ownedNode) == 0x10, "EcoOwnerNode::ownedNode");
static_assert(offsetof(EcoOwnerNode, entry) == 0x14, "EcoOwnerNode::entry");
static_assert(sizeof(EcoOwnerNode) == 0x18, "EcoOwnerNode size");

} /* namespace economyai */
} /* namespace engine */

#endif
