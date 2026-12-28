/*
 * EcoKindSlot.cpp - the constructor (0x198078D0) and the destructor body (0x19807AA0) of EcoKindSlot (see EcoKindSlot.hpp).
 */
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/support/EconomyMemory.hpp"
#include "engine/economyai/sector/EcoKindSlot.hpp"

namespace engine::economyai {

/* 0x198078D0 (thiscall, no arguments; ret 0):
 *   push ecx; mov eax,ecx; mov cl,[esp+3]; mov [eax+0x1E0],cl; zero [eax+0x1E4], [eax+0x1E8], [eax+0x1EC]; pop ecx; ret
 * [esp+3] is byte 3 of the pushed ECX, so the stored byte is the high byte of this. */
EcoKindSlot *EcoKindSlot::Construct()
{
    highAddressByte = static_cast<uint8_t>(reinterpret_cast<uintptr_t>(this) >> 24);
    vectorBegin = nullptr;
    vectorEnd = nullptr;
    vectorCapacityEnd = nullptr;
    return this;
}

/* 0x19807AA0 (thiscall, no arguments; ret 0):
 *   push ecx; push esi; mov esi,ecx; push [esi+0x1E4]; call operator delete (0x19814822); add esp,4; zero the three words */
void EcoKindSlot::Destruct()
{
    EconomyDelete(vectorBegin);
    vectorBegin = nullptr;
    vectorEnd = nullptr;
    vectorCapacityEnd = nullptr;
}

EcoKindSlot *CC_THISCALL S4R_EcoKindSlot_Construct(EcoKindSlot *self)
{
    EcoKindSlot *result = self->Construct();
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_EcoKindSlot_Destruct(EcoKindSlot *self)
{
    self->Destruct();
    S4R_NO_TAIL_JUMP();
}

} /* namespace engine::economyai */
