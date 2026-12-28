/*
 * EcoPhaseTimer.hpp - a profiling timer of EconomyAI.dll: it reads QueryPerformanceCounter and keeps the last 16 samples
 * (the listing of 0x19814550 prints them as "%5i x %6.3f ms"). The class name is a guess from that use. The field names
 * are guesses from the listings 0x19814300..0x19814510; the uses of +0x08 differ by protocol: 0x19814350 stores a counter
 * there, 0x198144C0 adds samples to it, 0x19814510 divides it by the sample count. Times are in milliseconds. The DLL
 * globals are read through GAME_VAR at their addresses in EconomyAI.dll.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOPHASETIMER_HPP
#define S4R_ENGINE_ECONOMYAI_ECOPHASETIMER_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"

namespace engine::economyai {

class EcoPhaseTimer {
public:
    /* 0x19814300 (cdecl, no arguments; ret 0): sets the frequency-ready flag, reads the performance frequency and stores
     * the milliseconds per counter tick (1.0 / frequency * 1000). */
    static void InitializeFrequency();

    /* 0x19814370 (thiscall, no arguments; ret 0; returns st0): the elapsed time from the start counter to the counter at
     * +0x08, in milliseconds. The counter difference is returned when it minus the tick difference (dwords at +0x10 and
     * +0x14) is below 1000 ms; otherwise the tick difference is returned. Kept in extended precision as the listing is. */
    long double ElapsedMilliseconds() const;

    /* 0x19814490 (thiscall, no arguments; ret 0): stores the current counter at +0x00 and clears the sample count. */
    void Reset();

    /* 0x198144B0 (thiscall, no arguments; ret 0): stores the current counter as lastStamp (+0x10), the start of the next
     * Sample. Callers pass other timer objects too (0x1981A360 in 0x1980B6C0), so the name stays with the layout. */
    void StampLastCounter();

    /* 0x198144C0 (thiscall, no arguments; ret 0): stores the current counter at +0x18, adds its difference to the qword at
     * +0x10 to +0x08 (the total) and records the difference in the sample ring; the sample count grows by one. */
    void Sample();

    /* 0x19814510 (thiscall, no arguments; ret 0; returns st0): the average sample in milliseconds (total / count, times the
     * scale), or 0.0 when no sample was taken. */
    long double AverageMilliseconds() const;

    /* 0x198142D0 (thiscall, no arguments; ret 0; returns this): runs InitializeFrequency when the frequency is not ready
     * yet, then sets the start and total counters to zero (the stamp and the ticks are left as they are). */
    EcoPhaseTimer *InitializeAndClear();

    /* 0x19814330 (thiscall, no arguments; ret 0): tickStart = GetTickCount(), then QueryPerformanceCounter(&startCounter).
     * The listing has no callers in EconomyAI.dll; eax is left as the last import result. */
    void Start();

    /* 0x19814350 (thiscall, no arguments; ret 0): QueryPerformanceCounter(&totalCounter), then tickEnd = GetTickCount().
     * No callers in EconomyAI.dll; eax is left as the last import result. */
    void Stop();

    /* 0x198143D0 (thiscall, two arguments: width and precision; ret 8; returns eax = the text buffer 0x1981A560, 0x20 bytes):
     * the elapsed milliseconds as text. With width 0 and precision 3 the format is "%.3f"; otherwise the format is built as
     * "%<width>.<precision>f" first. Names of the arguments are guesses from the format. */
    const char *FormatElapsed(int32_t width, int32_t precision) const;

    /* 0x19814550 (thiscall, no arguments; ret 0; returns eax = the line buffer 0x1981A410, 0x40 bytes): one report line
     * "%5i x %6.3f ms = %9.1f ms, %5.2f%%": sampleCount, AverageMilliseconds(), the elapsed milliseconds since startCounter
     * (1 counter tick when it is not positive) and totalCounter / elapsed * 100. The x87 division is kept in long double. */
    const char *FormatReportLine();

    /* DLL globals: the text buffers of FormatElapsed (0x1981A560) and FormatReportLine (0x1981A410) */
    static char *ElapsedTextBuffer() { return reinterpret_cast<char *>(0x1981A560u); }
    static char *ReportLineBuffer() { return reinterpret_cast<char *>(0x1981A410u); }

    /* DLL globals: the performance frequency (0x1981A450), the ready flag (0x1981A580) and the milliseconds per tick
     * (0x1981A558) */
    static int64_t &PerformanceFrequency() { return GAME_VAR(int64_t, 0x1981A450); }
    static uint32_t &FrequencyReady() { return GAME_VAR(uint32_t, 0x1981A580); }
    static double &MillisecondsPerTick() { return GAME_VAR(double, 0x1981A558); }

    int64_t startCounter;             /* +0x00: counter at Reset (0x19814490) */
    int64_t totalCounter;             /* +0x08: total of the samples (Sample), or a stop counter (0x19814350) */
    union {
        int64_t lastStamp;            /* +0x10: qword read by Sample as the previous stamp */
        struct {
            uint32_t tickStart;       /* +0x10: GetTickCount at the start (0x19814330) */
            uint32_t tickEnd;         /* +0x14: GetTickCount at the stop (0x19814350) */
        } ticks;
    };
    int64_t currentCounter;           /* +0x18: counter written by Sample */
    int64_t sampleCounters[16];       /* +0x20: the last 16 sample differences, indexed by the sample count */
    uint32_t sampleCount;             /* +0xA0: number of samples taken */
};

static_assert(offsetof(EcoPhaseTimer, startCounter) == 0x00, "EcoPhaseTimer::startCounter");
static_assert(offsetof(EcoPhaseTimer, totalCounter) == 0x08, "EcoPhaseTimer::totalCounter");
static_assert(offsetof(EcoPhaseTimer, lastStamp) == 0x10, "EcoPhaseTimer::lastStamp");
static_assert(offsetof(EcoPhaseTimer, currentCounter) == 0x18, "EcoPhaseTimer::currentCounter");
static_assert(offsetof(EcoPhaseTimer, sampleCounters) == 0x20, "EcoPhaseTimer::sampleCounters");
static_assert(offsetof(EcoPhaseTimer, sampleCount) == 0xA0, "EcoPhaseTimer::sampleCount");

/* hook thunks (defined in EcoPhaseTimer.cpp) */
void CC_CDECL S4R_EcoPhaseTimer_InitializeFrequency(void);
long double CC_THISCALL S4R_EcoPhaseTimer_ElapsedMilliseconds(EcoPhaseTimer *self);
void CC_THISCALL S4R_EcoPhaseTimer_StampLastCounter(EcoPhaseTimer *self);
void CC_THISCALL S4R_EcoPhaseTimer_Reset(EcoPhaseTimer *self);
void CC_THISCALL S4R_EcoPhaseTimer_Sample(EcoPhaseTimer *self);
long double CC_THISCALL S4R_EcoPhaseTimer_AverageMilliseconds(EcoPhaseTimer *self);
EcoPhaseTimer *CC_THISCALL S4R_EcoPhaseTimer_InitializeAndClear(EcoPhaseTimer *self);
void CC_THISCALL S4R_EcoPhaseTimer_Start(EcoPhaseTimer *self);
void CC_THISCALL S4R_EcoPhaseTimer_Stop(EcoPhaseTimer *self);
const char *CC_THISCALL S4R_EcoPhaseTimer_FormatElapsed(EcoPhaseTimer *self, int32_t width, int32_t precision);
const char *CC_THISCALL S4R_EcoPhaseTimer_FormatReportLine(EcoPhaseTimer *self);

} /* namespace engine::economyai */

#endif
