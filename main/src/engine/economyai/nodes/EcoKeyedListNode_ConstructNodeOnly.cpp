/*
 * EcoKeyedListNode_ConstructNodeOnly.cpp - EcoKeyedListNode::ConstructNodeOnly (0x198024B0, see EcoKeyedListNode.hpp).
 * The thunk at the bottom keeps the thiscall convention and ret 0.
 */
#include "msvc6.h"
#include "engine/economyai/nodes/EcoKeyedListNode.hpp"

namespace engine::economyai {

/* 0x198024B0 (thiscall, no arguments; ret 0; returns this):
 *   push esi; mov esi,ecx; call 0x19802C90 (EcoListNode::Construct); mov [esi],0x198160F8; mov eax,esi; pop esi; ret */
EcoKeyedListNode *EcoKeyedListNode::ConstructNodeOnly()
{
    EcoListNode::Construct();
    vtable = reinterpret_cast<void *>(kKeyedListNodeVtableAddress);
    return this;
}

/* ---- thunk: original calling convention and ret N ---- */

EcoKeyedListNode *CC_THISCALL S4R_EcoKeyedListNode_ConstructNodeOnly(EcoKeyedListNode *self)
{
    EcoKeyedListNode *result = self->ConstructNodeOnly();
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
