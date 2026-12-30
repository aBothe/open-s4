/*
 * EcoPartHolderNode.hpp - a list node of EconomyAI.dll (DLL table 0x198160E0) that holds one part object (+0x10, an
 * EcoKeyNode) and a value (+0x0C). The DLL has a twin with table 0x198160E8 that nothing reaches; it is not rebuilt. The class
 * name is a guess. The constructor reads four words of its second argument (a caller's record: words 3..6, the offsets
 * +0x0C..+0x18) for the part.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOPARTHOLDERNODE_HPP
#define S4R_ENGINE_ECONOMYAI_ECOPARTHOLDERNODE_HPP

#include <stddef.h>
#include <stdint.h>
#include "engine/economyai/nodes/EcoKeyNode.hpp"
#include "engine/economyai/nodes/EcoListNode.hpp"

namespace engine {
namespace economyai {

class EcoPartHolderNode final : public EcoListNode {
public:
    /* 0x19802140 (thiscall, two stack arguments; ret 8): the part is a new EcoKeyNode (null when the allocation fails) */
    EcoPartHolderNode(int32_t value, const int32_t *partWords);
    /* 0x198021D0 / 0x198021F0: deletes the part */
    ~EcoPartHolderNode() override;

    int32_t value0C;       /* +0x0C: the first argument of the constructor */
    EcoKeyNode *part;      /* +0x10 */
};

static_assert(offsetof(EcoPartHolderNode, value0C) == 0x0C, "EcoPartHolderNode::value0C");
static_assert(offsetof(EcoPartHolderNode, part) == 0x10, "EcoPartHolderNode::part");
static_assert(sizeof(EcoPartHolderNode) == 0x14, "EcoPartHolderNode size");

} /* namespace economyai */
} /* namespace engine */

#endif
