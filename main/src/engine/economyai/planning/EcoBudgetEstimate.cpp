/*
 * EcoBudgetEstimate.cpp - the list node of five numbers of EconomyAI.dll (see EcoBudgetEstimate.hpp). The destructor 0x19805090
 * only stores the base vtable.
 */
#include "msvc6.h"
#include "engine/economyai/planning/EcoBudgetEstimate.hpp"

namespace engine::economyai {

/* 0x19805030 (thiscall, ret 0x14; returns this):
 *   push esi; mov esi,ecx; call 0x19802C90; mov eax,[esp+8]; ...; mov [esi+0xC],eax; [esi+0x10],ecx; [esi+0x18],eax (4th);
 *   [esi],0x19816188; [esi+0x14],edx (3rd); [esi+0x1C],ecx (5th); mov eax,esi; ret 0x14 */
EcoBudgetEstimate::EcoBudgetEstimate(int32_t amountA, int32_t amountB, int32_t amountC, int32_t amountD, int32_t countE)
{
    this->amountA = amountA;
    this->amountB = amountB;
    this->amountD = amountD;
    this->amountC = amountC;
    this->countE = countE;
}

/* 0x198050A0 (thiscall, ret 0; x87 result in st0):
 *   mov eax,[ecx+0x1C]; mov ecx,[ecx+0x14]; lea eax,[eax+eax*2]; sub ecx,eax; add ecx,0x3E8; mov [esp],ecx; fild [esp]; ret
 * The integer arithmetic wraps as 32-bit; fild converts it exactly. */
double EcoBudgetEstimate::Score() const
{
    const uint32_t threeTimesCount = static_cast<uint32_t>(countE) * 3u;
    const uint32_t difference = static_cast<uint32_t>(amountC) - threeTimesCount + 0x3E8u;
    return static_cast<double>(static_cast<int32_t>(difference));
}

} /* namespace engine::economyai */
