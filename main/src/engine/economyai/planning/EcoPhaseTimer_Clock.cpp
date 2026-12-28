/*
 * EcoPhaseTimer_Clock.cpp - the clock functions of EcoPhaseTimer (see EcoPhaseTimer.hpp): 0x198142D0 (InitializeAndClear),
 * 0x19814330 (Start) and 0x19814350 (Stop). The names are guesses from the listings. The KERNEL32 imports are called through
 * the DLL's import slots in the original order.
 */
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/planning/EcoPhaseTimer.hpp"

namespace engine::economyai {

namespace {

/* IAT slots of KERNEL32.dll in EconomyAI.dll */
constexpr uintptr_t kIatQueryPerformanceCounter = 0x19816004u;
constexpr uintptr_t kIatGetTickCount = 0x19816008u;

/* BOOL QueryPerformanceCounter(LARGE_INTEGER *) and DWORD GetTickCount(void), both stdcall */
using QueryLargeIntegerFn = int(CC_STDCALL *)(int64_t *);
using GetTickCountFn = uint32_t(CC_STDCALL *)(void);

} /* namespace */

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

/* 0x19814330 (thiscall, no arguments; ret 0):
 *   [+0x10] = GetTickCount(); QueryPerformanceCounter(&[+0x00]) */
void EcoPhaseTimer::Start()
{
    ticks.tickStart = reinterpret_cast<GetTickCountFn>(IAT_PTR(kIatGetTickCount))();
    reinterpret_cast<QueryLargeIntegerFn>(IAT_PTR(kIatQueryPerformanceCounter))(&startCounter);
}

/* 0x19814350 (thiscall, no arguments; ret 0):
 *   QueryPerformanceCounter(&[+0x08]); [+0x14] = GetTickCount() */
void EcoPhaseTimer::Stop()
{
    reinterpret_cast<QueryLargeIntegerFn>(IAT_PTR(kIatQueryPerformanceCounter))(&totalCounter);
    ticks.tickEnd = reinterpret_cast<GetTickCountFn>(IAT_PTR(kIatGetTickCount))();
}

/* 0x198142D0 thunk: thiscall, no arguments, ret 0; returns this in eax */
EcoPhaseTimer *CC_THISCALL S4R_EcoPhaseTimer_InitializeAndClear(EcoPhaseTimer *self)
{
    EcoPhaseTimer *const result = self->InitializeAndClear();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x19814330 thunk: thiscall, no arguments, ret 0 */
void CC_THISCALL S4R_EcoPhaseTimer_Start(EcoPhaseTimer *self)
{
    self->Start();
    S4R_NO_TAIL_JUMP();
}

/* 0x19814350 thunk: thiscall, no arguments, ret 0 */
void CC_THISCALL S4R_EcoPhaseTimer_Stop(EcoPhaseTimer *self)
{
    self->Stop();
    S4R_NO_TAIL_JUMP();
}

} /* namespace engine::economyai */
