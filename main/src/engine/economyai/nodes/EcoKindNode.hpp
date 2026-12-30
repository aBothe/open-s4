/*
 * EcoKindNode.hpp - a list node of EconomyAI.dll with two values (DLL table 0x19816278; 0x1980AA50, 0x1980AA80, 0x1980AAA0).
 * The class name is a guess: a node of an EcoNodeList with an id and a kind (the two values the constructor stores at +0x0C
 * and +0x10). Its destructor does nothing of its own.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOKINDNODE_HPP
#define S4R_ENGINE_ECONOMYAI_ECOKINDNODE_HPP

#include <stddef.h>
#include <stdint.h>
#include "engine/economyai/nodes/EcoListNode.hpp"

namespace engine::economyai {

class EcoKindNode final : public EcoListNode {
public:
    /* 0x1980AA50 (thiscall, two arguments: the id, then the kind; ret 8) */
    EcoKindNode(int32_t id, int32_t kind) : id(id), kind(kind) {}

    int32_t id;            /* +0x0C */
    int32_t kind;          /* +0x10 */
};

static_assert(offsetof(EcoKindNode, id) == 0x0C, "EcoKindNode::id");
static_assert(offsetof(EcoKindNode, kind) == 0x10, "EcoKindNode::kind");
static_assert(sizeof(EcoKindNode) == 0x14, "EcoKindNode size");

} /* namespace engine::economyai */

#endif
