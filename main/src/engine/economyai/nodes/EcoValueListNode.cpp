/*
 * EcoValueListNode.cpp - the constructors, the destructor body and the scalar deleting destructor of EcoValueListNode (see the
 * header). The thunks at the bottom keep each original entry's calling convention and ret size.
 */
#include "msvc6.h"
#include "engine/economyai/support/EconomyMemory.hpp"
#include "engine/economyai/nodes/EcoValueListNode.hpp"

namespace engine::economyai {

namespace {

/* the EcoListNode table that DestructBody restores (0x1980A930: mov [ecx], 0x198160D0) */
constexpr uintptr_t kListNodeVtableAddress = 0x198160D0u;

} /* namespace */

/* 0x1980A8C0 (thiscall, ret 0; returns this):
 *   push esi; mov esi, ecx; call 0x19802C90 (EcoListNode::Construct); [esi] = 0x19816268; mov eax, esi; ret */
EcoValueListNode *EcoValueListNode::InitializeEmpty()
{
    Construct();
    vtable = reinterpret_cast<void *>(kVtableAddress);
    return this;
}

/* 0x1980A900 (thiscall, 3 arguments, ret 0xC; returns this):
 *   push esi; mov esi, ecx; call 0x19802C90; [esi+0xC] = arg1; [esi+0x10] = arg2; [esi+0x14] = arg3; [esi] = 0x19816268 */
EcoValueListNode *EcoValueListNode::InitializeWithValues(int32_t firstValueArgument, int32_t secondValueArgument,
                                                         int32_t thirdValueArgument)
{
    Construct();
    firstValue = firstValueArgument;
    secondValue = secondValueArgument;
    thirdValue = thirdValueArgument;
    vtable = reinterpret_cast<void *>(kVtableAddress);
    return this;
}

/* 0x1980A930 (thiscall, ret 0): mov [ecx], 0x198160D0; ret */
void EcoValueListNode::DestructBody()
{
    vtable = reinterpret_cast<void *>(kListNodeVtableAddress);
}

/* 0x1980A8E0 (thiscall, 1 argument, ret 4; returns this):
 *   push esi; mov esi, ecx; call 0x1980A930; if (flags & 1) operator delete(esi); mov eax, esi; ret 4 */
EcoValueListNode *EcoValueListNode::DeletingDestructor(uint8_t flags)
{
    DestructBody();
    if ((flags & 1u) != 0)
        EconomyDelete(this);
    return this;
}

/* 0x1980A8C0 thunk */
EcoValueListNode *CC_THISCALL S4R_EcoValueListNode_InitializeEmpty(EcoValueListNode *self)
{
    EcoValueListNode *result = self->InitializeEmpty();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x1980A900 thunk */
EcoValueListNode *CC_THISCALL S4R_EcoValueListNode_InitializeWithValues(EcoValueListNode *self, int32_t firstValue,
                                                                        int32_t secondValue, int32_t thirdValue)
{
    EcoValueListNode *result = self->InitializeWithValues(firstValue, secondValue, thirdValue);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x1980A930 thunk */
void CC_THISCALL S4R_EcoValueListNode_DestructBody(EcoValueListNode *self)
{
    self->DestructBody();
    S4R_NO_TAIL_JUMP();
}

/* 0x1980A8E0 thunk */
EcoValueListNode *CC_THISCALL S4R_EcoValueListNode_DeletingDestructor(EcoValueListNode *self, uint8_t flags)
{
    EcoValueListNode *result = self->DeletingDestructor(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
