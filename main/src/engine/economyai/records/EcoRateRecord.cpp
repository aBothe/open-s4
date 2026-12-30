/*
 * EcoRateRecord.cpp - EcoRateRecord of EconomyAI.dll (see EcoRateRecord.hpp). The destructor 0x198078B0 only stores the base
 * vtable.
 */
#include "engine/economyai/records/EcoRateRecord.hpp"

namespace engine::economyai {

/* 0x19807860 (thiscall, three arguments; ret 0xC; returns this): base constructor, then the vtable and the three values */
EcoRateRecord::EcoRateRecord(int32_t firstValue, int32_t secondValue, int32_t thirdValue)
{
    this->firstValue = firstValue;
    this->secondValue = secondValue;
    this->thirdValue = thirdValue;
}

/* 0x198078C0 (thiscall, ret 0; returns st0): fild dword [ecx+0x14] - the value is converted exactly, no rounding to float */
double EcoRateRecord::Score() const
{
    return static_cast<double>(thirdValue);
}

} /* namespace engine::economyai */
