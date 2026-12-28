/*
 * EcoOwnerNode_ConstructNodeOnly.cpp - EcoOwnerNode::ConstructNodeOnly (0x19802020, see EcoOwnerNode.hpp). The thunk at the
 * bottom keeps the thiscall convention and ret 0.
 */
#include "msvc6.h"
#include "engine/economyai/nodes/EcoOwnerNode.hpp"

namespace engine {
namespace economyai {

/* 0x19802020 (thiscall, no arguments; ret 0; returns this):
 *   push esi; mov esi,ecx; call 0x19802C90 (EcoListNode::Construct); mov [esi],0x198160D8; mov eax,esi; pop esi; ret */
EcoOwnerNode *EcoOwnerNode::ConstructNodeOnly()
{
    EcoListNode::Construct();
    vtable = reinterpret_cast<void *>(kVtableAddress);
    return this;
}

/* ---- thunk: original calling convention and ret N ---- */

EcoOwnerNode *CC_THISCALL S4R_EcoOwnerNode_ConstructNodeOnly(EcoOwnerNode *self)
{
    EcoOwnerNode *result = self->ConstructNodeOnly();
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace economyai */
} /* namespace engine */
