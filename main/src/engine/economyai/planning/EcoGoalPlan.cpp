/*
 * EcoGoalPlan.cpp - the object with vtable 0x19816170 of EconomyAI.dll (see EcoGoalPlan.hpp). The thunks at the bottom keep the
 * calling convention and the ret N of each original entry.
 */
#include "msvc6.h"
#include "engine/economyai/support/EconomyMemory.hpp"
#include "engine/economyai/planning/EcoGoalPlan.hpp"

namespace engine::economyai {

namespace {

/* 0x19802C90 (thiscall, ret 0): the base constructor (not rebuilt) */
using EcoGoalPlanBaseConstructFn = void(CC_THISCALL *)(void *self);

/* 0x19804A10 (thiscall, ret 0): the destructor body of this class (not rebuilt yet; it frees the two lists of the object) */
using EcoGoalPlanBodyFn = void(CC_THISCALL *)(void *self);

} /* namespace */

/* 0x19804740 (thiscall, three arguments, ret 0xC; returns this):
 *   call 0x19802C90; the first argument is stored at +0x20 (dword), its low byte at +0x30 and +0x40; the second at +0x50, the
 *   third at +0x58; +0x2C, +0x34, +0x38, +0x3C, +0x44, +0x48, +0x4C, +0x5C, +0x60, +0x68, +0x6C = 0; +0x10 = 7; +0x14 = 2;
 *   vtable 0x19816170; mov eax,esi; ret 0xC */
EcoGoalPlan *EcoGoalPlan::Construct(int32_t firstValue, int32_t secondValue, int32_t thirdValue)
{
    reinterpret_cast<EcoGoalPlanBaseConstructFn>(static_cast<uintptr_t>(0x19802C90u))(this);
    firstArgument = firstValue;
    firstArgumentLowByte = static_cast<uint8_t>(firstValue);
    firstArgumentLowByteCopy = static_cast<uint8_t>(firstValue);
    secondArgument = secondValue;
    thirdArgument = thirdValue;
    unmappedWordAt2C = 0;
    unmappedWordAt34 = 0;
    unmappedWordAt38 = 0;
    unmappedWordAt3C = 0;
    unmappedWordAt44 = 0;
    unmappedWordAt48 = 0;
    unmappedWordAt4C = 0;
    unmappedWordAt5C = 0;
    unmappedWordAt60 = 0;
    unmappedWordAt68 = 0;
    unmappedWordAt6C = 0;
    initialCode10 = 7;
    initialCode14 = 2;
    vtable = reinterpret_cast<void *>(0x19816170u);
    return this;
}

/* 0x198047B0 (thiscall, one argument, ret 4; returns this):
 *   push esi; mov esi,ecx; call 0x19804A10; test byte [esp+8],1; je; push esi; call 0x19814822 (delete); mov eax,esi; ret 4 */
void *EcoGoalPlan::DeletingDestructor(uint32_t flags)
{
    reinterpret_cast<EcoGoalPlanBodyFn>(static_cast<uintptr_t>(0x19804A10u))(this);
    if ((flags & 1u) != 0)
        EconomyDelete(this);
    return this;
}

/* ---- thunks: original calling convention and ret N ---- */

EcoGoalPlan *CC_THISCALL S4R_EcoGoalPlan_Construct(EcoGoalPlan *self, int32_t firstArgument, int32_t secondArgument,
                                                   int32_t thirdArgument)
{
    EcoGoalPlan *result = self->Construct(firstArgument, secondArgument, thirdArgument);
    S4R_NO_TAIL_JUMP();
    return result;
}

void *CC_THISCALL S4R_EcoGoalPlan_DeletingDestructor(EcoGoalPlan *self, uint32_t flags)
{
    void *result = self->DeletingDestructor(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
