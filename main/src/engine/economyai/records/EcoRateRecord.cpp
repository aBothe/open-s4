/*
 * EcoRateRecord.cpp - EcoRateRecord (vtable 0x19816214) of EconomyAI.dll. Names are guesses (see the header).
 */
#include "engine/economyai/records/EcoRateRecord.hpp"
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

/* 0x19807860 (thiscall, three arguments; ret 0xC; returns this): base constructor, then the vtable and the three values */
EcoRateRecord *EcoRateRecord::Construct(int32_t firstValue, int32_t secondValue, int32_t thirdValue)
{
    CallBaseConstruct(this);
    this->firstValue = firstValue;
    vtableAddress = reinterpret_cast<void *>(static_cast<uintptr_t>(0x19816214u));
    this->secondValue = secondValue;
    this->thirdValue = thirdValue;
    return this;
}

/* 0x19807890 (thiscall, one argument: flags; ret 4; returns this): body, then the block itself when bit 0 is set */
EcoRateRecord *EcoRateRecord::DeletingDestructor(uint32_t flags)
{
    DestructBody();
    if ((flags & 1u) != 0)
        EconomyDelete(this);
    return this;
}

/* 0x198078B0 (thiscall, ret 0): the vtable becomes the base one, 0x198160D0 */
void EcoRateRecord::DestructBody()
{
    vtableAddress = reinterpret_cast<void *>(static_cast<uintptr_t>(0x198160D0u));
}

/* 0x198078C0 (thiscall, ret 0; returns st0): fild dword [ecx+0x14] - the value is converted exactly, no rounding to float */
long double EcoRateRecord::ThirdValueAsExtended() const
{
    return static_cast<long double>(thirdValue);
}

/* hook thunks: the calling convention and the stack cleanup of each original; S4R_NO_TAIL_JUMP keeps the ret visible */
EcoRateRecord *CC_THISCALL S4R_EcoRateRecord_Construct(EcoRateRecord *self, int32_t firstValue, int32_t secondValue,
                                                       int32_t thirdValue)
{
    EcoRateRecord *result = self->Construct(firstValue, secondValue, thirdValue);
    S4R_NO_TAIL_JUMP();
    return result;
}

EcoRateRecord *CC_THISCALL S4R_EcoRateRecord_DeletingDestructor(EcoRateRecord *self, uint32_t flags)
{
    EcoRateRecord *result = self->DeletingDestructor(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_EcoRateRecord_DestructBody(EcoRateRecord *self)
{
    self->DestructBody();
    S4R_NO_TAIL_JUMP();
}

long double CC_THISCALL S4R_EcoRateRecord_ThirdValueAsExtended(EcoRateRecord *self)
{
    long double result = self->ThirdValueAsExtended();
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
