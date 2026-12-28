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

/* ---- thunks: original calling convention and ret N ---- */

EcoSlotRecord *CC_THISCALL S4R_EcoSlotRecord_Initialize(EcoSlotRecord *self, int32_t key)
{
    EcoSlotRecord *result = self->Initialize(key);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_EcoSlotRecord_Destruct(EcoSlotRecord *self)
{
    self->Destruct();
    S4R_NO_TAIL_JUMP();
}

} /* namespace engine::economyai */
