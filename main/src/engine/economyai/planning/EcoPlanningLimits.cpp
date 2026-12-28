/*
 * EcoPlanningLimits.cpp - the default limit store of EconomyAI.dll (see EcoPlanningLimits.hpp).
 */
#include "msvc6.h"
#include "engine/economyai/planning/EcoPlanningLimits.hpp"

namespace engine::economyai {

/* 0x1980E220 (stdcall, ret 0xC):
 *   mov eax,[esp+8]; mov ecx,[esp+0xC]; mov dword [eax],0x1F4; mov dword [ecx],0x190; xor al,al; ret 0xC */
bool EcoPlanningLimits::StoreDefaults(void *owner, int32_t *first, int32_t *second)
{
    *first = 0x1F4;
    *second = 0x190;
    return false;
}

/* hook thunk: 0x1980E220 (stdcall, ret 0xC) */
bool CC_STDCALL S4R_EcoPlanningLimits_StoreDefaults(void *owner, int32_t *first, int32_t *second)
{
    bool r = EcoPlanningLimits::StoreDefaults(owner, first, second);
    /* not a tail call: a jump at the end would hide this slot's ret 0xC from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}

} /* namespace engine::economyai */
