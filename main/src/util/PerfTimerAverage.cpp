/**
 * @file PerfTimerAverage.cpp
 * @brief util::PerfTimer::AverageLapMs (0x59B0D0): the mean lap in milliseconds (x87 in the original)
 * @details
 *   The original keeps the quotient in st(0) at 80 bits; here it is double, so the last bit can differ. The value
 *   is a frame statistic (display only).
 */

#include "msvc6.h"
#include "util/PerfTimer.hpp"

namespace util {

/* 0x59B0D0 AverageLapMs (original listing, to its last ret):
 *   0059b0d0 mov eax, dword ptr [ecx + 0xa0]
 *   0059b0d6 sub esp, 8
 *   0059b0d9 test eax, eax
 *   0059b0db jbe 0x59b0fc
 *   0059b0dd fild qword ptr [ecx + 8]
 *   0059b0e0 mov dword ptr [esp], eax
 *   0059b0e4 mov dword ptr [esp + 4], 0
 *   0059b0ec fild qword ptr [esp]
 *   0059b0f0 fdivp st(1)
 *   0059b0f2 fmul qword ptr [0xa32cc8]
 *   0059b0f8 add esp, 8
 *   0059b0fb ret
 *   0059b0fc fld qword ptr [0x604f90]
 *   0059b102 add esp, 8
 *   0059b105 ret
 */
double PerfTimer::AverageLapMs() const
{
    /* the zero result (0x604F90, 0.0) when no lap was taken */
    if (count == 0)
        return 0.0;
    /* total (signed qword) divided by the count, then the milliseconds per tick (0xA32CC8) */
    const double mean = static_cast<double>(static_cast<int64_t>(total)) / static_cast<double>(static_cast<uint64_t>(count));
    return mean * PerfTimer::MillisecondsPerTick();
}

} /* namespace util */

/* hook entry point (thiscall, no arguments, plain ret; the result is returned in st(0)) */
double CC_THISCALL S4R_PerfTimer_AverageLapMs(util::PerfTimer *self)
{
    const double result = self->AverageLapMs();
    S4R_NO_TAIL_JUMP();
    return result;
}
