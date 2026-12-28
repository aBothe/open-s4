/*
 * EcoNoResult.cpp - the always-0 answer of EconomyAI.dll (see EcoNoResult.hpp).
 */
#include "msvc6.h"
#include "engine/economyai/support/EcoNoResult.hpp"

namespace engine::economyai {

/* 0x1980EAB0 (stdcall, ret 8): xor eax,eax; ret 8 */
uint32_t EcoNoResult::Answer(void *first, uint32_t second)
{
    return 0;
}

/* hook thunk: 0x1980EAB0 (stdcall, ret 8) */
uint32_t CC_STDCALL S4R_EcoNoResult_Answer(void *first, uint32_t second)
{
    uint32_t r = EcoNoResult::Answer(first, second);
    /* not a tail call: a jump at the end would hide this slot's ret 8 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}

} /* namespace engine::economyai */
