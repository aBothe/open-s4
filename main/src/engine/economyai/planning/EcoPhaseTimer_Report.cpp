/*
 * EcoPhaseTimer_Report.cpp - the text functions of EcoPhaseTimer (see EcoPhaseTimer.hpp): 0x198143D0 (FormatElapsed) and
 * 0x19814550 (FormatReportLine). Both print with MSVCRT _snprintf through its import slot, as the original does. The
 * floating-point values are display only, so long double is used where the listing uses x87 extended precision.
 */
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/planning/EcoPhaseTimer.hpp"

namespace engine::economyai {

namespace {

/* IAT slots of KERNEL32.dll and MSVCRT.dll in EconomyAI.dll */
constexpr uintptr_t kIatQueryPerformanceCounter = 0x19816004u;
constexpr uintptr_t kIatSnprintf = 0x19816044u;

/* QueryPerformanceCounter(LARGE_INTEGER *), stdcall */
using QueryLargeIntegerFn = int(CC_STDCALL *)(int64_t *);

/* int _snprintf(char *buffer, size_t count, const char *format, ...), cdecl */
using SnprintfFn = int(CC_CDECL *)(char *, uint32_t, const char *, ...);

/* sizes of the two text buffers (the original's snprintf counts) */
constexpr uint32_t kElapsedTextSize = 0x20u;
constexpr uint32_t kReportLineSize = 0x40u;

/* the scale of the share in percent (0x198162F0 = 100.0) */
constexpr long double kPercent = 100.0L;

} /* namespace */

/* 0x198143D0 (thiscall, two arguments: width, precision; ret 8; returns eax = the buffer 0x1981A560):
 *   if (width == 0 && precision == 3) snprintf(buffer, 0x20, "%.3f", ElapsedMilliseconds());
 *   else { snprintf(format, 0x20, "%%%i.%if", width, precision); snprintf(buffer, 0x20, format, ElapsedMilliseconds()); } */
const char *EcoPhaseTimer::FormatElapsed(int32_t width, int32_t precision) const
{
    char *const outputBuffer = ElapsedTextBuffer();
    SnprintfFn snprintfFunction = reinterpret_cast<SnprintfFn>(IAT_PTR(kIatSnprintf));
    if (width == 0 && precision == 3) {
        const double milliseconds = static_cast<double>(ElapsedMilliseconds());
        snprintfFunction(outputBuffer, kElapsedTextSize, "%.3f", milliseconds);
        return outputBuffer;
    }
    char formatBuffer[kElapsedTextSize];
    snprintfFunction(formatBuffer, kElapsedTextSize, "%%%i.%if", width, precision);
    const double milliseconds = static_cast<double>(ElapsedMilliseconds());
    snprintfFunction(outputBuffer, kElapsedTextSize, formatBuffer, milliseconds);
    return outputBuffer;
}

/* 0x19814550 (thiscall, no arguments; ret 0; returns eax = the buffer 0x1981A410, 0x40 bytes):
 *   now = QueryPerformanceCounter; elapsed = now - [+0x00], 1 when not positive (signed 64-bit);
 *   snprintf(buffer, 0x40, "%5i x %6.3f ms = %9.1f ms, %5.2f%%", [+0xA0], AverageMilliseconds(),
 *            elapsed * [0x1981A558], [+0x08] / elapsed * 100) */
const char *EcoPhaseTimer::FormatReportLine()
{
    int64_t now = 0;
    reinterpret_cast<QueryLargeIntegerFn>(IAT_PTR(kIatQueryPerformanceCounter))(&now);
    int64_t elapsedCounter = now - startCounter;
    if (elapsedCounter <= 0)
        elapsedCounter = 1;
    const double elapsedMilliseconds = static_cast<double>(static_cast<long double>(elapsedCounter) * MillisecondsPerTick());
    const double averageMilliseconds = static_cast<double>(AverageMilliseconds());
    const double sharePercent =
        static_cast<double>(static_cast<long double>(totalCounter) / static_cast<long double>(elapsedCounter) * kPercent);
    SnprintfFn snprintfFunction = reinterpret_cast<SnprintfFn>(IAT_PTR(kIatSnprintf));
    snprintfFunction(ReportLineBuffer(), kReportLineSize, "%5i x %6.3f ms = %9.1f ms, %5.2f%%", static_cast<int32_t>(sampleCount),
                     averageMilliseconds, elapsedMilliseconds, sharePercent);
    return ReportLineBuffer();
}

/* 0x198143D0 thunk: thiscall, two stack arguments, ret 8; returns the buffer in eax */
const char *CC_THISCALL S4R_EcoPhaseTimer_FormatElapsed(EcoPhaseTimer *self, int32_t width, int32_t precision)
{
    const char *const result = self->FormatElapsed(width, precision);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x19814550 thunk: thiscall, no arguments, ret 0; returns the buffer in eax */
const char *CC_THISCALL S4R_EcoPhaseTimer_FormatReportLine(EcoPhaseTimer *self)
{
    const char *const result = self->FormatReportLine();
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
