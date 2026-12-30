/*
 * EcoListNode.cpp - the node base of the EconomyAI.dll list (see EcoListNode.hpp).
 */
#include "msvc6.h"
#include "engine/economyai/nodes/EcoListNode.hpp"

namespace engine {
namespace economyai {

EcoListNode::~EcoListNode()
{
}

/* 0x19802CB0 (thiscall, ret 4): fild dword ptr [ecx+8]; ret 4. The value is the index converted to a float (st0). */
float EcoListNode::IndexAsFloat(int32_t ignoredArgument) const
{
    (void)ignoredArgument;
    return static_cast<float>(index);
}

/* ---- thunks: original calling convention and ret N ---- */

void CC_THISCALL S4R_EcoListNode_StepDownToBaseVtable(EcoListNode *self)
{
    EcoListNode::StoreBaseVtable(self);
    S4R_NO_TAIL_JUMP();
}

/* 0x198051B0 (slot 0 of the record table 0x19816128; the body of 0x19802000): steps down and frees on bit 0 */
EcoListNode *CC_THISCALL S4R_EcoListNode_ScalarDeletingDestructor(EcoListNode *self, uint8_t flags)
{
    EcoListNode::StoreBaseVtable(self);
    if ((flags & 1) != 0)
        operator delete(self);
    S4R_NO_TAIL_JUMP();
    return self;
}

float CC_THISCALL S4R_EcoListNode_IndexAsFloat(EcoListNode *self, int32_t ignoredArgument)
{
    const float result = self->EcoListNode::IndexAsFloat(ignoredArgument);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace economyai */
} /* namespace engine */
