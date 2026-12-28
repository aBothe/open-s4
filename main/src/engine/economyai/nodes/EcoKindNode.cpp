/*
 * EcoKindNode.cpp - the constructor and the destructors of EcoKindNode (EconomyAI.dll, vtable 0x19816278). The base constructor is the
 * rebuilt EcoListNode::Construct (0x19802C90), called directly.
 */
#include "msvc6.h"
#include "engine/economyai/support/EconomyMemory.hpp"
#include "engine/economyai/nodes/EcoKindNode.hpp"

namespace engine::economyai {

/* 0x1980AA50 (thiscall, two arguments: the id, then the kind; ret 8; returns this) */
EcoKindNode *EcoKindNode::Construct(int32_t id, int32_t kind)
{
    listNode.Construct();
    this->id = id;
    listNode.vtable = reinterpret_cast<void *>(static_cast<uintptr_t>(kVtableAddress));
    this->kind = kind;
    return this;
}

/* 0x1980AA80 (thiscall, one argument: flags; ret 4; returns this) */
EcoKindNode *EcoKindNode::DeletingDestructor(uint32_t flags)
{
    DestructBody();
    if ((flags & 1u) != 0)
        EconomyDelete(this);
    return this;
}

/* 0x1980AAA0 (thiscall, no arguments; ret 0): the vtable becomes the base one, 0x198160D0 */
void EcoKindNode::DestructBody()
{
    listNode.vtable = reinterpret_cast<void *>(static_cast<uintptr_t>(EcoListNode::kVtableAddress));
}

/* hook thunks: the calling convention and the stack cleanup of each original; S4R_NO_TAIL_JUMP keeps the ret visible */
EcoKindNode *CC_THISCALL S4R_EcoKindNode_Construct(EcoKindNode *self, int32_t id, int32_t kind)
{
    EcoKindNode *result = self->Construct(id, kind);
    S4R_NO_TAIL_JUMP();
    return result;
}

EcoKindNode *CC_THISCALL S4R_EcoKindNode_DeletingDestructor(EcoKindNode *self, uint32_t flags)
{
    EcoKindNode *result = self->DeletingDestructor(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_EcoKindNode_DestructBody(EcoKindNode *self)
{
    self->DestructBody();
    S4R_NO_TAIL_JUMP();
}

} /* namespace engine::economyai */
