/*
 * EcoSlotRecord.cpp - the record of EcoGoalSlots (see EcoSlotRecord.hpp). The thunks at the bottom keep the calling convention.
 */
#include "msvc6.h"
#include "engine/economyai/records/EcoSlotRecord.hpp"

namespace engine::economyai {

/* 0x19804010 (thiscall, one argument, ret 4; returns this):
 *   mov eax,ecx; mov ecx,[esp+4]; mov [eax],ecx; xor ecx,ecx; mov [eax+4],ecx; mov [eax+8],ecx; mov [eax+0xC],0x50; ret 4 */
EcoSlotRecord *EcoSlotRecord::Initialize(int32_t keyValue)
{
    key = keyValue;
    zeroedWordA = 0;
    zeroedWordB = 0;
    constantWord = 0x50;
    return this;
}

/* 0x19804030 (thiscall, ret 0): ret */
void EcoSlotRecord::Destruct()
{
}

} /* namespace engine::economyai */
