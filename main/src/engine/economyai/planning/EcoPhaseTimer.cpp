/*
 * EcoPhaseTimer.cpp - the profiling timer of EconomyAI.dll (see EcoPhaseTimer.hpp). The KERNEL32 functions are called through
 * the DLL's import slots as the original does. The floating-point code is extended precision (the x87 stack of the listing):
 * long double is x87 extended on this target.
 */
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/planning/EcoPhaseTimer.hpp"

namespace engine::economyai {

namespace {

/* IAT slots of KERNEL32.dll in EconomyAI.dll */
constexpr uintptr_t kIatQueryPerformanceFrequency = 0x19816000u;
constexpr uintptr_t kIatQueryPerformanceCounter = 0x19816004u;

/* BOOL QueryPerformanceFrequency(LARGE_INTEGER *) and QueryPerformanceCounter(LARGE_INTEGER *), stdcall */
using QueryLargeIntegerFn = int(CC_STDCALL *)(int64_t *);

/* 1.0 and 1000.0 (0x198162D0 and 0x198162E8): the scale of the listing 0x19814300 */
constexpr double kOne = 1.0;
constexpr double kMillisecondsPerSecond = 1000.0;

} /* namespace */

/* 0x19814300 (cdecl, no arguments; ret 0):
 *   [0x1981A450] = frequency via QueryPerformanceFrequency; [0x1981A580] = 1;
 *   [0x1981A558] = (1.0 / frequency) * 1000.0 (fild, fdivr 1.0, fmul 1000.0, fstp qword) */
void EcoPhaseTimer::InitializeFrequency()
{
    FrequencyReady() = 1u;
    ((QueryLargeIntegerFn)IAT_PTR(kIatQueryPerformanceFrequency))(&PerformanceFrequency());
    MillisecondsPerTick() = static_cast<double>(kOne / static_cast<long double>(PerformanceFrequency()) * kMillisecondsPerSecond);
}

/* 0x19814490 (thiscall, ret 0):
 *   push esi; mov esi, ecx; QueryPerformanceCounter(esi); [esi+0xA0] = 0; pop esi; ret */
void EcoPhaseTimer::Reset()
{
    ((QueryLargeIntegerFn)IAT_PTR(kIatQueryPerformanceCounter))(&startCounter);
    sampleCount = 0;
}

/* 0x198144C0 (thiscall, ret 0):
 *   QueryPerformanceCounter(&[+0x18]); delta = [+0x18] - [+0x10] (qword); [+8] += delta;
 *   [+0x20 + (count & 0xF) * 8] = delta; count++ */
void EcoPhaseTimer::Sample()
{
    ((QueryLargeIntegerFn)IAT_PTR(kIatQueryPerformanceCounter))(&currentCounter);
    const uint64_t delta = static_cast<uint64_t>(currentCounter) - static_cast<uint64_t>(lastStamp);
    totalCounter = static_cast<int64_t>(static_cast<uint64_t>(totalCounter) + delta);
    sampleCounters[sampleCount & 0xFu] = static_cast<int64_t>(delta);
    ++sampleCount;
}

/* 0x19814300 thunk: cdecl, no arguments, ret 0 */
void CC_CDECL S4R_EcoPhaseTimer_InitializeFrequency(void)
{
    EcoPhaseTimer::InitializeFrequency();
    S4R_NO_TAIL_JUMP();
}

/* 0x19814490 thunk: thiscall, no arguments, ret 0 */
void CC_THISCALL S4R_EcoPhaseTimer_Reset(EcoPhaseTimer *self)
{
    self->Reset();
    S4R_NO_TAIL_JUMP();
}

/* 0x198144C0 thunk: thiscall, no arguments, ret 0 */
void CC_THISCALL S4R_EcoPhaseTimer_Sample(EcoPhaseTimer *self)
{
    self->Sample();
    S4R_NO_TAIL_JUMP();
}

} /* namespace engine::economyai */
