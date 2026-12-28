/*
 * EcoWeightedMatches.cpp - the weighted count of EconomyAI.dll (0x1980CBF0, stdcall, ret 0x18), see EcoWeightedMatches.hpp.
 */
#include "msvc6.h"
#include "engine/economyai/support/EconomyMemory.hpp"
#include "engine/economyai/support/EcoWeightedMatches.hpp"

namespace engine::economyai {

/* 0x1980CBF0 (stdcall, six arguments; ret 0x18; eax = sum):
 *   edi = weight: 0x14 for kind 0x60, 5 for kind 0x70, else 1.
 *   for (i = 0; begin != 0 && i < (unsigned)((end - begin) >> 2); ++i) if (begin[i] == value) sum += weight;
 *   operator delete(begin); return sum.
 * The loop bound is compared unsigned, as the original's jae. */
uint32_t EcoWeightedMatches::Sum(int32_t kind, int32_t value, uint32_t unusedThird, int32_t *begin, int32_t *end,
                                 uint32_t unusedSixth)
{
    (void)unusedThird;
    (void)unusedSixth;

    uint32_t weight = 1;
    if (kind == 0x60)
        weight = 0x14;
    else if (kind == 0x70)
        weight = 5;

    uint32_t sum = 0;
    if (begin != nullptr) {
        const int32_t count = static_cast<int32_t>(reinterpret_cast<uintptr_t>(end) - reinterpret_cast<uintptr_t>(begin)) >> 2;
        for (uint32_t index = 0; index < static_cast<uint32_t>(count); ++index) {
            if (begin[index] == value)
                sum += weight;
        }
    }
    EconomyDelete(begin);
    return sum;
}

/* ---- thunk: original calling convention and ret N ---- */

uint32_t CC_STDCALL S4R_EcoWeightedMatches_Sum(int32_t kind, int32_t value, uint32_t unusedThird, int32_t *begin, int32_t *end,
                                               uint32_t unusedSixth)
{
    const uint32_t result = EcoWeightedMatches::Sum(kind, value, unusedThird, begin, end, unusedSixth);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
