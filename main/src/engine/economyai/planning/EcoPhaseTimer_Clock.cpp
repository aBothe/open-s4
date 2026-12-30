/*
 * EcoPhaseTimer_Clock.cpp - 0x198142D0 (EcoPhaseTimer::InitializeAndClear, see EcoPhaseTimer.hpp).
 */
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/planning/EcoPhaseTimer.hpp"

namespace engine::economyai {

/* 0x198142D0 (thiscall, no arguments; ret 0; returns this):
 *   if [0x1981A580] == 0, InitializeFrequency(); [+0x00] = 0; [+0x08] = 0; return this */
EcoPhaseTimer *EcoPhaseTimer::InitializeAndClear()
{
    if (FrequencyReady() == 0u)
        InitializeFrequency();
    startCounter = 0;
    totalCounter = 0;
    return this;
}

/* 0x198142D0 thunk: thiscall, no arguments, ret 0; returns this in eax */
EcoPhaseTimer *CC_THISCALL S4R_EcoPhaseTimer_InitializeAndClear(EcoPhaseTimer *self)
{
    EcoPhaseTimer *const result = self->InitializeAndClear();
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
