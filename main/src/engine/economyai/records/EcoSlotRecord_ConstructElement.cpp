/*
 * EcoSlotRecord_ConstructElement.cpp - the element constructor 0x19804000 that the array constructor iterator calls.
 */
#include "msvc6.h"
#include "engine/economyai/records/EcoSlotRecord.hpp"

namespace engine::economyai {

/* 0x19804000 (thiscall, ret 0; eax = this): mov eax,ecx; ret */
EcoSlotRecord *EcoSlotRecord::ConstructElement()
{
    return this;
}

} /* namespace engine::economyai */
