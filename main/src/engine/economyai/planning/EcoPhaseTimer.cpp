/*
 * EcoPhaseTimer.cpp - the profiling timer of EconomyAI.dll (see EcoPhaseTimer.hpp). The KERNEL32 functions are called through
 * the DLL's import slots as the original does. The floating-point code is extended precision (the x87 stack of the listing):
 * long double is x87 extended on this target, and the comparison of the listing 0x19814370 is kept as written there.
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

/* 1.0 and 1000.0 (0x198162D0 and 0x198162E8): the scale of the listing 0x19814300 and the threshold of 0x19814370 */
constexpr double kOne = 1.0;
constexpr double kMillisecondsPerSecond = 1000.0;

/* 0x198162C8 (0.0): the average of an empty timer (0x19814510) */
constexpr double kEmptyAverage = 0.0;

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

/* 0x19814370 (thiscall, ret 0; st0 = result):
 *   counter = ([+8] - [+0]) as qword; ms = (long double)counter * [0x1981A558];
 *   tickMs = (double)(int32)([+0x14] - [+0x10]); if (ms - tickMs < 1000.0) return ms; else return tickMs */
long double EcoPhaseTimer::ElapsedMilliseconds() const
{
    const uint64_t counterDifference = static_cast<uint64_t>(totalCounter) - static_cast<uint64_t>(startCounter);
    const long double counterMilliseconds = static_cast<long double>(static_cast<int64_t>(counterDifference)) * MillisecondsPerTick();
    const double tickMilliseconds = static_cast<double>(static_cast<int32_t>(ticks.tickEnd - ticks.tickStart));
    if (counterMilliseconds - tickMilliseconds < kMillisecondsPerSecond)
        return counterMilliseconds;
    return tickMilliseconds;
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

/* 0x19814510 (thiscall, ret 0; st0 = result):
 *   count = [+0xA0] (unsigned); if count == 0 return 0.0;
 *   return ((long double)[+8] / count) * [0x1981A558] */
long double EcoPhaseTimer::AverageMilliseconds() const
{
    if (sampleCount == 0u)
        return kEmptyAverage;
    return static_cast<long double>(totalCounter) / static_cast<long double>(sampleCount) * MillisecondsPerTick();
}

/* 0x19814300 thunk: cdecl, no arguments, ret 0 */
void CC_CDECL S4R_EcoPhaseTimer_InitializeFrequency(void)
{
    EcoPhaseTimer::InitializeFrequency();
    S4R_NO_TAIL_JUMP();
}

/* 0x19814370 thunk: thiscall, no arguments, ret 0; the result is returned in st0 */
long double CC_THISCALL S4R_EcoPhaseTimer_ElapsedMilliseconds(EcoPhaseTimer *self)
{
    const long double result = self->ElapsedMilliseconds();
    S4R_NO_TAIL_JUMP();
    return result;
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

/* 0x19814510 thunk: thiscall, no arguments, ret 0; the result is returned in st0 */
long double CC_THISCALL S4R_EcoPhaseTimer_AverageMilliseconds(EcoPhaseTimer *self)
{
    const long double result = self->AverageMilliseconds();
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
