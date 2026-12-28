/*
 * EcoSectorRecord_Limits.cpp - the limit and count methods of EcoSectorRecord (0x19805590, 0x198055D0, 0x19805930; see
 * EcoSectorRecord.hpp). The owner's code limits and counts are read through its EcoSectorStorage functions by address (0x1980DB90,
 * 0x1980DC50: open functions outside this file); the evaluator is owner->parent->evaluatorObject.
 */
#include "msvc6.h"
#include "engine/economyai/sector/EcoSectorParent.hpp"
#include "engine/economyai/sector/EcoSectorRecord.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"

namespace engine::economyai {

namespace {

/* 0x1980DB90 (open, thiscall on the owner, one argument: the code; ret 4; returns eax): the limit of a code */
using OwnerCodeLimitFn = int32_t(CC_THISCALL *)(void *owner, int32_t code);

/* 0x1980DC50 (open, thiscall on the owner, one argument: key54; ret 4; returns the count) */
using OwnerKeyCountFn = int32_t(CC_THISCALL *)(void *owner, int32_t key54);

/* VFUNC index 36 (offset +0x90 of the evaluator's table): stdcall, the evaluator is its first argument; returns eax */
using EvaluatorSlotThirtySixFn = int32_t(CC_STDCALL *)(void *evaluator, int32_t argument);

/* VFUNC index 38 (offset +0x98 of the evaluator's table): stdcall, the evaluator is its first argument; returns eax */
using EvaluatorSlotThirtyEightFn = int32_t(CC_STDCALL *)(void *evaluator, int32_t argument);

/* VFUNC index 78 (offset +0x138): thiscall on the evaluator, one argument; returns eax */
using EvaluatorSlotSeventyEightFn = int32_t(CC_THISCALL *)(void *evaluator, int32_t argument);

/* VFUNC index 80 (offset +0x140): thiscall on the evaluator, one argument; returns eax (not used by the caller) */
using EvaluatorSlotEightyFn = int32_t(CC_THISCALL *)(void *evaluator, int32_t argument);

/* the codes whose limits EvaluateLimitTotal sums, and the keys PushCountedLimitToEvaluator counts */
constexpr int32_t kLimitCodeFirst = 0x11;
constexpr int32_t kLimitCodeSecond = 4;
constexpr int32_t kLimitCodeThird = 1;

/* the arguments of the evaluator's calls in EvaluateLimitTotal */
constexpr int32_t kLimitTotalSlotArgumentFirst = 0x22;
constexpr int32_t kLimitTotalSlotArgumentSecond = 8;

/* the evaluator's slot arguments in PushCountedLimitToEvaluator */
constexpr int32_t kCountedLimitSlotArgument = 1;
constexpr int32_t kCountedLimitSlotEightyArgument = 0xC;

/* the bounds of the value PushCountedLimitToEvaluator passes to slot 78 */
constexpr int32_t kCountedLimitMinimum = 5;
constexpr int32_t kCountedLimitMaximum = 0x50;

/* the bounds of the value ClampedCountFromValue returns */
constexpr int32_t kClampedCountMinimum = 5;
constexpr int32_t kClampedCountMaximum = 15;
constexpr int32_t kClampedCountOffset = 20;
constexpr int32_t kClampedCountDivisor = 6;
constexpr int32_t kClampedCountBias = 5;

} /* namespace */

/* 0x19805590 (stdcall, one argument; ret 4; returns eax):
 *   eax = ((value - 20) / 6) + 5, then 5 when below 5 and 15 when above 15 (the listing divides by the magic 0x2AAAAAAB, which
 *   is a signed division by 6 with the sign correction) */
int32_t EcoSectorRecord::ClampedCountFromValue(int32_t value)
{
    const int32_t scaled = (value - kClampedCountOffset) / kClampedCountDivisor + kClampedCountBias;
    if (scaled < kClampedCountMinimum)
        return kClampedCountMinimum;
    if (scaled > kClampedCountMaximum)
        return kClampedCountMaximum;
    return scaled;
}

/* 0x198055D0 (thiscall, no arguments; ret 0; returns eax):
 *   x = L(0x11) + L(4) + L(1) + 2 (L = 0x1980DB90 on the owner);
 *   r1 = slot36(evaluator, 0x22) (stdcall); edi = r1 + 2 * (5 * x) = r1 + 10 * x; return slot36(evaluator, 8) + edi */
int32_t EcoSectorRecord::EvaluateLimitTotal()
{
    void *evaluator = owner->parent->evaluatorObject;
    const int32_t firstLimit = reinterpret_cast<OwnerCodeLimitFn>(0x1980DB90u)(owner, kLimitCodeFirst);
    const int32_t secondLimit = reinterpret_cast<OwnerCodeLimitFn>(0x1980DB90u)(owner, kLimitCodeSecond);
    const int32_t thirdLimit = reinterpret_cast<OwnerCodeLimitFn>(0x1980DB90u)(owner, kLimitCodeThird);
    const int32_t x = firstLimit + secondLimit + thirdLimit + 2;
    const int32_t firstSlot = reinterpret_cast<EvaluatorSlotThirtySixFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 36)))(
        evaluator, kLimitTotalSlotArgumentFirst);
    const int32_t fiveTimesX = x * 5;
    const int32_t scaledFirst = firstSlot + fiveTimesX * 2;
    const int32_t secondSlot = reinterpret_cast<EvaluatorSlotThirtySixFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 36)))(
        evaluator, kLimitTotalSlotArgumentSecond);
    return secondSlot + scaledFirst;
}

/* 0x19805930 (thiscall, no arguments; ret 0; returns eax):
 *   edi = C(0x11) + C(4) + C(1) (C = 0x1980DC50 on the owner); esi = slot38(evaluator, 1) (stdcall);
 *   esi = 7 * edi + 10 at first; if (eax - esi < 10) esi = eax - 10; clamp esi to 5..80;
 *   slot80(evaluator, 0xC); return slot78(evaluator, esi) (eax as it is) */
int32_t EcoSectorRecord::PushCountedLimitToEvaluator()
{
    const int32_t firstCount = reinterpret_cast<OwnerKeyCountFn>(0x1980DC50u)(owner, kLimitCodeFirst);
    const int32_t secondCount = reinterpret_cast<OwnerKeyCountFn>(0x1980DC50u)(owner, kLimitCodeSecond);
    const int32_t thirdCount = reinterpret_cast<OwnerKeyCountFn>(0x1980DC50u)(owner, kLimitCodeThird);
    const int32_t countSum = firstCount + secondCount + thirdCount;

    void *evaluator = owner->parent->evaluatorObject;
    const int32_t slotOneResult = reinterpret_cast<EvaluatorSlotThirtyEightFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 38)))(
        evaluator, kCountedLimitSlotArgument);
    int32_t value = countSum * 7 + 10;
    if (slotOneResult - value < 10)
        value = slotOneResult - 10;
    if (value < kCountedLimitMinimum)
        value = kCountedLimitMinimum;
    else if (value > kCountedLimitMaximum)
        value = kCountedLimitMaximum;

    reinterpret_cast<EvaluatorSlotEightyFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 80)))(evaluator,
                                                                                               kCountedLimitSlotEightyArgument);
    return reinterpret_cast<EvaluatorSlotSeventyEightFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 78)))(evaluator, value);
}

/* ---- thunks: original calling convention and ret N ---- */

int32_t CC_STDCALL S4R_EcoSectorRecord_ClampedCountFromValue(int32_t value)
{
    const int32_t result = EcoSectorRecord::ClampedCountFromValue(value);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_EcoSectorRecord_EvaluateLimitTotal(EcoSectorRecord *self)
{
    const int32_t result = self->EvaluateLimitTotal();
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_EcoSectorRecord_PushCountedLimitToEvaluator(EcoSectorRecord *self)
{
    const int32_t result = self->PushCountedLimitToEvaluator();
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
