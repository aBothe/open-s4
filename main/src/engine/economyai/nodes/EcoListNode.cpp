/*
 * EcoListNode.cpp - the node base of the EconomyAI.dll list (see EcoListNode.hpp). The thunks at the bottom keep the calling
 * convention and the ret N of each original entry.
 */
#include "msvc6.h"
#include "engine/economyai/nodes/EcoListNode.hpp"
#include "engine/economyai/support/EconomyMemory.hpp"

namespace engine {
namespace economyai {

/* 0x19802C90 (thiscall, ret 0):
 *   mov eax,ecx; xor ecx,ecx; mov [eax],0x198160D0; mov [eax+8],ecx; mov [eax+4],ecx; ret */
void EcoListNode::Construct()
{
    vtable = reinterpret_cast<void *>(kVtableAddress);
    next = nullptr;
    index = 0;
}

/* 0x19802000 (thiscall, one argument (a byte, al); ret 4; returns this):
 *   mov al,[esp+4]; push esi; mov esi,ecx; test al,1; mov [esi],0x198160D0; je skip; push esi; call operator delete
 *   (0x19814822); add esp,4; skip: mov eax,esi; pop esi; ret 4 */
EcoListNode *EcoListNode::ScalarDeletingDestructor(uint8_t flags)
{
    vtable = reinterpret_cast<void *>(kVtableAddress);
    if ((flags & 1) != 0)
        EconomyDelete(this);
    return this;
}

/* 0x19802CB0 (thiscall, ret 4): fild dword ptr [ecx+8]; ret 4. The value is the index converted to a float (st0). */
float EcoListNode::IndexAsFloat(int32_t ignoredArgument) const
{
    (void)ignoredArgument;
    return static_cast<float>(index);
}

/* 0x198051A0 (thiscall, ret 0): mov dword [ecx],0x198160D0; ret */
void EcoListNode::StepDownToBaseVtable()
{
    vtable = reinterpret_cast<void *>(kVtableAddress);
}

/* ---- thunks: original calling convention and ret N ---- */

void CC_THISCALL S4R_EcoListNode_StepDownToBaseVtable(EcoListNode *self)
{
    self->StepDownToBaseVtable();
    S4R_NO_TAIL_JUMP();
}

EcoListNode *CC_THISCALL S4R_EcoListNode_ScalarDeletingDestructor(EcoListNode *self, uint8_t flags)
{
    EcoListNode *result = self->ScalarDeletingDestructor(flags);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return result;
}

EcoListNode *CC_THISCALL S4R_EcoListNode_Construct(EcoListNode *self)
{
    self->Construct();
    S4R_NO_TAIL_JUMP();
    return self; /* the original leaves this in eax; EcoAllocatedRecord reads it */
}

float CC_THISCALL S4R_EcoListNode_IndexAsFloat(EcoListNode *self, int32_t ignoredArgument)
{
    const float result = self->IndexAsFloat(ignoredArgument);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace economyai */
} /* namespace engine */
