/*
 * EcoBudgetEstimate.cpp - the record of five numbers of EconomyAI.dll (see EcoBudgetEstimate.hpp). The thunks at the bottom keep
 * the calling convention and the ret N of each original entry.
 */
#include "msvc6.h"
#include "engine/economyai/records/EcoBaseRecordCalls.hpp"
#include "engine/economyai/planning/EcoBudgetEstimate.hpp"
#include "engine/economyai/support/EconomyMemory.hpp"

namespace engine::economyai {

/* 0x19805030 (thiscall, ret 0x14; returns this):
 *   push esi; mov esi,ecx; call 0x19802C90; mov eax,[esp+8]; ...; mov [esi+0xC],eax; [esi+0x10],ecx; [esi+0x18],eax (4th);
 *   [esi],0x19816188; [esi+0x14],edx (3rd); [esi+0x1C],ecx (5th); mov eax,esi; ret 0x14 */
EcoBudgetEstimate *EcoBudgetEstimate::Construct(int32_t amountA, int32_t amountB, int32_t amountC, int32_t amountD, int32_t countE)
{
    ConstructBaseRecord(this);
    this->amountA = amountA;
    this->amountB = amountB;
    this->amountD = amountD;
    vtable = kVtable;
    this->amountC = amountC;
    this->countE = countE;
    return this;
}

/* 0x19805070 (thiscall, ret 4; returns this):
 *   push esi; mov esi,ecx; call 0x19805090; test byte [esp+8],1; je +; push esi; call operator delete (0x19814822); add esp,4;
 *   mov eax,esi; pop esi; ret 4 */
EcoBudgetEstimate *EcoBudgetEstimate::DeletingDestructor(int32_t deleteFlags)
{
    ResetToBaseVtable();
    if ((deleteFlags & 1) != 0)
        EconomyDelete(this);
    return this;
}

/* 0x19805090 (thiscall, ret 0): mov dword [ecx],0x198160D0; ret */
void EcoBudgetEstimate::ResetToBaseVtable()
{
    StepDownToBaseRecordVtable(this);
}

/* 0x198050A0 (thiscall, ret 0; x87 result in st0):
 *   mov eax,[ecx+0x1C]; mov ecx,[ecx+0x14]; lea eax,[eax+eax*2]; sub ecx,eax; add ecx,0x3E8; mov [esp],ecx; fild [esp]; ret
 * The integer arithmetic wraps as 32-bit; fild converts it exactly. */
double EcoBudgetEstimate::EstimateValue() const
{
    const uint32_t threeTimesCount = static_cast<uint32_t>(countE) * 3u;
    const uint32_t difference = static_cast<uint32_t>(amountC) - threeTimesCount + 0x3E8u;
    return static_cast<double>(static_cast<int32_t>(difference));
}

/* ---- hook thunks ---- */

EcoBudgetEstimate *CC_THISCALL S4R_EcoBudgetEstimate_Construct(EcoBudgetEstimate *self, int32_t amountA, int32_t amountB,
                                                               int32_t amountC, int32_t amountD, int32_t countE)
{
    EcoBudgetEstimate *result = self->Construct(amountA, amountB, amountC, amountD, countE);
    S4R_NO_TAIL_JUMP();
    return result;
}

EcoBudgetEstimate *CC_THISCALL S4R_EcoBudgetEstimate_DeletingDestructor(EcoBudgetEstimate *self, int32_t deleteFlags)
{
    EcoBudgetEstimate *result = self->DeletingDestructor(deleteFlags);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_EcoBudgetEstimate_ResetToBaseVtable(EcoBudgetEstimate *self)
{
    self->ResetToBaseVtable();
    S4R_NO_TAIL_JUMP();
}

double CC_THISCALL S4R_EcoBudgetEstimate_EstimateValue(EcoBudgetEstimate *self)
{
    const double value = self->EstimateValue();
    S4R_NO_TAIL_JUMP();
    return value;
}

} /* namespace engine::economyai */
