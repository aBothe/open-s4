/*
 * EcoActionNode.cpp - constructor, deleting destructor and destructor body of EcoActionNode (see EcoActionNode.hpp). The
 * thunks at the bottom keep the original calling convention and ret N of each entry.
 */
#include "msvc6.h"
#include "engine/economyai/planning/EcoActionNode.hpp"
#include "engine/economyai/support/EconomyMemory.hpp"

namespace engine {
namespace economyai {

/* 0x19801F60 (thiscall, ret 8; returns this):
 *   push esi; mov esi,ecx; call 0x19802C90 (EcoListNode::Construct); mov [esi+0xC],arg1; mov [esi],0x198160C8;
 *   mov [esi+0x10],arg2; mov eax,esi; pop esi; ret 8 */
EcoActionNode *EcoActionNode::Construct(int32_t actionIdArgument, int32_t prNrArgument)
{
    EcoListNode::Construct();
    actionId = actionIdArgument;
    vtable = reinterpret_cast<void *>(kVtableAddress);
    prNr = prNrArgument;
    return this;
}

/* 0x19801F90 (thiscall, ret 4; returns this):
 *   push esi; mov esi,ecx; call 0x19801FF0; test byte [esp+8],1; je skip; push esi; call operator delete; skip: mov eax,esi; ret 4 */
EcoActionNode *EcoActionNode::DeletingDestructor(uint32_t flags)
{
    DestructorBody();
    if ((flags & 1u) != 0)
        EconomyDelete(this);
    return this;
}

/* 0x19801FF0 (thiscall, ret 0): mov [ecx],0x198160D0; ret. The base table is the one of EcoListNode. */
void EcoActionNode::DestructorBody()
{
    vtable = reinterpret_cast<void *>(EcoListNode::kVtableAddress);
}

/* ---- thunks: original calling convention and ret N ---- */

EcoActionNode *CC_THISCALL S4R_EcoActionNode_Construct(EcoActionNode *self, int32_t actionId, int32_t prNr)
{
    EcoActionNode *result = self->Construct(actionId, prNr);
    S4R_NO_TAIL_JUMP();
    return result;
}

EcoActionNode *CC_THISCALL S4R_EcoActionNode_DeletingDestructor(EcoActionNode *self, uint32_t flags)
{
    EcoActionNode *result = self->DeletingDestructor(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_EcoActionNode_DestructorBody(EcoActionNode *self)
{
    self->DestructorBody();
    S4R_NO_TAIL_JUMP();
}

} /* namespace economyai */
} /* namespace engine */
