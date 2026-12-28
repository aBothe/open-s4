/* game/statistics/CPlayerStatisticGraph_Largest.cpp - the steps of largest (the value of the top of the scale, +0x10) that the message
 * procedures of the statistic panels make: ShrinkLargest and GrowLargest. They are the same instructions in 0x56C680 (dialog 0x1C) and
 * 0x56AFC0 (dialog 0x4B); the callers pass the rescale redraw of their panel (0x56C4F0 or 0x56AE30).
 *   ShrinkLargest (0x56C7EA for dialog 0x1C, 0x56B130 for dialog 0x4B): largest = largest - largest * 0.1 (0x602A10). When the result is
 *     below 10 (0x602A00), largest = 10 (0x41200000). Then the redraw.
 *   GrowLargest (0x56CA48 and 0x56C826; 0x56B3C9 and 0x56B173): largest = largest + largest * 0.1. When the result is above 9999 (0x602A0C),
 *     largest = 9999 (the literal 0x461C3C00 is 9999.0f as well). Then the redraw.
 * The original's x87 code (dialog 0x1C, 0x56C7EA; the grow path is the same with fadd and the 0x602A0C compare):
 *     fld   dword ptr [0xa30d50]        ; largest
 *     fmul  dword ptr [0x602a10]        ; * 0.1
 *     fsubr dword ptr [0xa30d50]        ; largest - largest * 0.1
 *     fst   dword ptr [0xa30d50]
 *     fcomp dword ptr [0x602a00]        ; 10.0
 *     fnstsw ax
 *     test  ah, 1                       ; below 10: clamp
 * and the grow path (0x56CA48):
 *     fld   dword ptr [0xa30d50]
 *     fmul  dword ptr [0x602a10]
 *     fadd  dword ptr [0xa30d50]
 *     fst   dword ptr [0xa30d50]
 *     fcomp dword ptr [0x602a0c]        ; 9999.0
 *     fnstsw ax
 *     test  ah, 0x41                    ; not above 9999: keep
 * The original keeps the 80-bit product and sum and stores a float; plain float arithmetic here may differ in the last bit.
 * The value is display-only (the scale of the graph). */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "game/statistics/CPlayerStatisticGraph.hpp"

namespace game::statistics {

namespace {

/* 0.1 (the step), 10.0 (the lower limit), 9999.0 (the upper limit of a step; the clamp value is the same float) */
const uintptr_t kStepFactorAddress = EXE_ADDRESS(0x00602A10);
const uintptr_t kLowerLimitAddress = EXE_ADDRESS(0x00602A00);
const uintptr_t kUpperStepLimitAddress = EXE_ADDRESS(0x00602A0C);

float FloatAt(uintptr_t address)
{
    return *reinterpret_cast<const float *>(address);
}

} /* namespace */

/* 0x56C7EA (dialog 0x1C) and 0x56B130 (dialog 0x4B): the value goes down by a tenth, at least 10, then the redraw */
void CPlayerStatisticGraph::ShrinkLargest(void (*redrawRescaled)())
{
    largest = largest - largest * FloatAt(kStepFactorAddress);
    if (largest < FloatAt(kLowerLimitAddress))
        largest = 10.0f;
    redrawRescaled();
}

/* 0x56CA48 and 0x56C826 (dialog 0x1C), 0x56B3C9 and 0x56B173 (dialog 0x4B): the value goes up by a tenth, at most 9999, then the redraw */
void CPlayerStatisticGraph::GrowLargest(void (*redrawRescaled)())
{
    largest = largest + largest * FloatAt(kStepFactorAddress);
    if (largest > FloatAt(kUpperStepLimitAddress))
        largest = 9999.0f;
    redrawRescaled();
}

} /* namespace game::statistics */
