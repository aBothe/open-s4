/*
 * EcoPhaseTimer_StampLastCounter.cpp - 0x198144B0 of EconomyAI.dll (EcoPhaseTimer::StampLastCounter, a name guess from the
 * layout: it stores the counter in lastStamp at +0x10). The KERNEL32 import is called through the DLL's import slot as the
 * original does. Listing:
 *   add ecx, 0x10; push ecx; call [0x19816004] (QueryPerformanceCounter); ret
 */
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/planning/EcoPhaseTimer.hpp"

namespace engine::economyai {

namespace {

/* IAT slot of QueryPerformanceCounter(LARGE_INTEGER *) in KERNEL32.dll, stdcall */
constexpr uintptr_t kIatQueryPerformanceCounter = 0x19816004u;
using QueryLargeIntegerFn = int(CC_STDCALL *)(int64_t *);

} /* namespace */

/* 0x198144B0 (thiscall, no arguments; ret 0) */
void EcoPhaseTimer::StampLastCounter()
{
    ((QueryLargeIntegerFn)IAT_PTR(kIatQueryPerformanceCounter))(&lastStamp);
}

/* 0x198144B0 thunk: thiscall, no arguments, ret 0 */
void CC_THISCALL S4R_EcoPhaseTimer_StampLastCounter(EcoPhaseTimer *self)
{
    self->StampLastCounter();
    S4R_NO_TAIL_JUMP();
}

} /* namespace engine::economyai */
