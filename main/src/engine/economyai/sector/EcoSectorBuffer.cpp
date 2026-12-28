/*
 * EcoSectorBuffer.cpp - the block release of EconomyAI.dll (see EcoSectorBuffer.hpp).
 */
#include "msvc6.h"
#include "engine/economyai/sector/EcoSectorBuffer.hpp"
#include "engine/economyai/support/EconomyMemory.hpp"

namespace engine::economyai {

/* 0x1980EA00 (thiscall, ret 0):
 *   push ecx; push esi; mov esi,ecx; mov eax,[esi+0x40]; push eax; ...; call 0x19814822 (operator delete); add esp,4;
 *   xor eax,eax; mov [esi+0x40],eax; mov [esi+0x44],eax; mov [esi+0x48],eax; pop esi; pop ecx; ret */
void EcoSectorBuffer::ReleaseBlock()
{
    EconomyDelete(block);
    block = nullptr;
    blockCountA = 0;
    blockCountB = 0;
}

/* hook thunk: 0x1980EA00 (thiscall, ret 0) */
void CC_THISCALL S4R_EcoSectorBuffer_ReleaseBlock(EcoSectorBuffer *self)
{
    self->ReleaseBlock();
    /* not a tail call: a jump at the end would hide this slot's ret 0 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

} /* namespace engine::economyai */
