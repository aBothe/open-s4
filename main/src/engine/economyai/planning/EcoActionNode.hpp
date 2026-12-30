/*
 * EcoActionNode.hpp - a list node of EconomyAI.dll that carries an action id and a priority number (DLL table 0x198160C8,
 * derived from EcoListNode). The class name is a guess: the debug output at 0x19801FB0 prints "ActionId = " and ",PrNr = " for
 * these two fields, so the member names come from that text. Its destructor (0x19801F90 / 0x19801FF0) does nothing of its own.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOACTIONNODE_HPP
#define S4R_ENGINE_ECONOMYAI_ECOACTIONNODE_HPP

#include <stddef.h>
#include <stdint.h>
#include "engine/economyai/nodes/EcoListNode.hpp"

namespace engine {
namespace economyai {

class EcoActionNode final : public EcoListNode {
public:
    /* 0x19801F60 (thiscall, two stack arguments: actionId, prNr; ret 8) */
    EcoActionNode(int32_t actionId, int32_t prNr) : actionId(actionId), prNr(prNr) {}

    int32_t actionId; /* +0x0C */
    int32_t prNr;     /* +0x10 */
};

static_assert(offsetof(EcoActionNode, actionId) == 0x0C, "EcoActionNode::actionId");
static_assert(offsetof(EcoActionNode, prNr) == 0x10, "EcoActionNode::prNr");
static_assert(sizeof(EcoActionNode) == 0x14, "EcoActionNode size");

} /* namespace economyai */
} /* namespace engine */

#endif
