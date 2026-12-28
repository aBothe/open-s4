/*
 * EcoActionNode.hpp - a list node of EconomyAI.dll that carries an action id and a priority number (vtable 0x198160C8, derived
 * from EcoListNode). The class name is a guess: the debug output at 0x19801FB0 prints "ActionId = " and ",PrNr = " for these two
 * fields, so the member names come from that text.
 * Rebuilt: 0x19801F60 (constructor), 0x19801F90 (deleting destructor), 0x19801FF0 (destructor body).
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOACTIONNODE_HPP
#define S4R_ENGINE_ECONOMYAI_ECOACTIONNODE_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/nodes/EcoListNode.hpp"

namespace engine {
namespace economyai {

class EcoActionNode : public EcoListNode {
public:
    /* 0x198160C8 is the vptr of this class (its slot 0 is the deleting destructor 0x19801F90, slot 1 is EcoListNode's IndexAsFloat) */
    static constexpr uintptr_t kVtableAddress = 0x198160C8u;

    /* 0x19801F60 (thiscall, two stack arguments: actionId, prNr; ret 8; returns this) */
    EcoActionNode *Construct(int32_t actionId, int32_t prNr);
    /* 0x19801F90 (thiscall, one stack argument: flags; ret 4; returns this) */
    EcoActionNode *DeletingDestructor(uint32_t flags);
    /* 0x19801FF0 (thiscall, no arguments; ret 0): resets the vptr to the EcoListNode table 0x198160D0 */
    void DestructorBody();

    int32_t actionId; /* +0x0C */
    int32_t prNr;     /* +0x10 */
};

static_assert(offsetof(EcoActionNode, actionId) == 0x0C, "EcoActionNode::actionId");
static_assert(offsetof(EcoActionNode, prNr) == 0x10, "EcoActionNode::prNr");
static_assert(sizeof(EcoActionNode) == 0x14, "EcoActionNode size");

EcoActionNode *CC_THISCALL S4R_EcoActionNode_Construct(EcoActionNode *self, int32_t actionId, int32_t prNr);
EcoActionNode *CC_THISCALL S4R_EcoActionNode_DeletingDestructor(EcoActionNode *self, uint32_t flags);
void CC_THISCALL S4R_EcoActionNode_DestructorBody(EcoActionNode *self);

} /* namespace economyai */
} /* namespace engine */

#endif
