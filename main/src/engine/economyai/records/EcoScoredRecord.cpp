/*
 * EcoScoredRecord.cpp - the scored record of EconomyAI.dll (see EcoScoredRecord.hpp). The thunks at the bottom keep the
 * calling convention and the ret N of each original entry.
 */
#include "msvc6.h"
#include "engine/economyai/records/EcoBaseRecordCalls.hpp"
#include "engine/economyai/records/EcoScoredRecord.hpp"

namespace engine::economyai {

/* 0x19806D20 (thiscall, ret 0x10; returns this):
 *   push esi; mov esi,ecx; call 0x19802C90; mov eax,[esp+8] -> [esi+0xC]; mov ecx,[esp+0xC] -> [esi+0x10];
 *   mov edx,[esp+0x10] -> [esi+0x14]; mov eax,[esp+0x14] -> [esi+0x18]; mov [esi],0x198161E8; mov eax,esi; ret 0x10 */
EcoScoredRecord *EcoScoredRecord::Construct(int32_t rating, int32_t argumentB, int32_t argumentC, int32_t argumentD)
{
    ConstructBaseRecord(this);
    this->rating = rating;
    this->argumentB = argumentB;
    this->argumentC = argumentC;
    this->argumentD = argumentD;
    vtable = kVtable;
    return this;
}

/* 0x19806D50 (thiscall, ret 0; x87 result in st0): push ecx; mov edx,[ecx+0xC]; mov eax,0x3E8; sub eax,edx; mov [esp],eax;
 * fild [esp]; pop ecx; ret */
double EcoScoredRecord::RemainingScore() const
{
    return static_cast<double>(static_cast<int32_t>(0x3E8u - static_cast<uint32_t>(rating)));
}

/* ---- hook thunks ---- */

EcoScoredRecord *CC_THISCALL S4R_EcoScoredRecord_Construct(EcoScoredRecord *self, int32_t rating, int32_t argumentB,
                                                           int32_t argumentC, int32_t argumentD)
{
    EcoScoredRecord *result = self->Construct(rating, argumentB, argumentC, argumentD);
    S4R_NO_TAIL_JUMP();
    return result;
}

double CC_THISCALL S4R_EcoScoredRecord_RemainingScore(EcoScoredRecord *self)
{
    const double value = self->RemainingScore();
    S4R_NO_TAIL_JUMP();
    return value;
}

} /* namespace engine::economyai */
