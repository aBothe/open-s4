/*
 * EcoCounterRecord.cpp - EcoCounterRecord (vtable 0x1981620C) of EconomyAI.dll. Names are guesses (see the header).
 */
#include "engine/economyai/records/EcoCounterRecord.hpp"
#include "engine/economyai/support/EconomyMemory.hpp"

namespace engine::economyai {

namespace {

/* 0x19802C90 (thiscall, no argument; ret 0): base constructor of vtable 0x198160D0 */
using BaseConstructFn = void(CC_THISCALL *)(void *self);

void CallBaseConstruct(void *self)
{
    reinterpret_cast<BaseConstructFn>(static_cast<uintptr_t>(0x19802C90u))(self);
}

} /* namespace */

/* 0x198077D0 (thiscall, three arguments; ret 0xC; returns this): base constructor, then the vtable and the three values */
EcoCounterRecord *EcoCounterRecord::Construct(int32_t firstValue, int32_t secondValue, int32_t thirdValue)
{
    CallBaseConstruct(this);
    this->firstValue = firstValue;
    vtableAddress = reinterpret_cast<void *>(static_cast<uintptr_t>(0x1981620Cu));
    this->secondValue = secondValue;
    this->thirdValue = thirdValue;
    return this;
}

/* 0x19807800 (thiscall, one argument: flags; ret 4; returns this): body, then the block itself when bit 0 is set */
EcoCounterRecord *EcoCounterRecord::DeletingDestructor(uint32_t flags)
{
    DestructBody();
    if ((flags & 1u) != 0)
        EconomyDelete(this);
    return this;
}

/* 0x19807820 (thiscall, ret 0): the vtable becomes the base one, 0x198160D0 */
void EcoCounterRecord::DestructBody()
{
    vtableAddress = reinterpret_cast<void *>(static_cast<uintptr_t>(0x198160D0u));
}

/* hook thunks: the calling convention and the stack cleanup of each original; S4R_NO_TAIL_JUMP keeps the ret visible */
EcoCounterRecord *CC_THISCALL S4R_EcoCounterRecord_Construct(EcoCounterRecord *self, int32_t firstValue, int32_t secondValue,
                                                             int32_t thirdValue)
{
    EcoCounterRecord *result = self->Construct(firstValue, secondValue, thirdValue);
    S4R_NO_TAIL_JUMP();
    return result;
}

EcoCounterRecord *CC_THISCALL S4R_EcoCounterRecord_DeletingDestructor(EcoCounterRecord *self, uint32_t flags)
{
    EcoCounterRecord *result = self->DeletingDestructor(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_EcoCounterRecord_DestructBody(EcoCounterRecord *self)
{
    self->DestructBody();
    S4R_NO_TAIL_JUMP();
}

} /* namespace engine::economyai */
