/* util/PerfTimer.hpp - the performance-counter timer that the game's frame statistics use (the owner class is not known; the
 * name PerfTimer is a guess). The object has no vtable. Its layout, from the functions below:
 *   +0x00 start (QWORD): the counter read by Reset (0x59B050)
 *   +0x08 total (QWORD): the sum of the laps taken by AddSinceMark (0x59B080)
 *   +0x10 mark (QWORD): the counter read by Mark (0x59B070)
 *   +0x18 sample (QWORD): the counter read by AddSinceMark
 *   +0x20 ring (16 QWORDs): the laps, the lap n goes to ring[n & 15]
 *   +0xA0 count (DWORD): the number of laps taken
 * The frequency setup 0x59AEC0 is rebuilt (S4R_PerfTimer_SetupFrequency; it stores the milliseconds per tick at 0xA32CC8).
 * The lap reports 0x59B110 (LapSummaryText) and 0x59B1B0 (LapHistoryText) are x87 code: they are inline asm copied from the
 * listing (PerfTimer_Sweep7.cpp). The float reports of the timer 0x59AF30, 0x59AF90, 0x59B0D0 are rebuilt elsewhere
 * (util::ProfileTimer, PerfTimerAverage.cpp).
 */
#ifndef S4R_UTIL_PERFTIMER_HPP
#define S4R_UTIL_PERFTIMER_HPP

#include "msvc6.h"

namespace util {

class PerfTimer {
public:
    /* the milliseconds per tick of the counter (0xA32CC8), set by the frequency setup 0x59AEC0 */
    static inline double s_millisecondsPerTick = 0.0;
    static double &MillisecondsPerTick() { return s_millisecondsPerTick; }

    /* the flag that the frequency setup 0x59AEC0 has run (0xA32CF0) and the counts per second it read (0xA32BC0) */
    static uint32_t &FrequencyReady() { static uint32_t value{}; return value; }
    static int64_t &Frequency() { static int64_t value{}; return value; }

    /* the texts of the lap reports (0xA32B80 and 0xA32BC8), written by the inline asm */
    static inline char s_lapSummaryText[0x40] = {};
    static inline char s_lapHistoryText[0x100] = {};

    /* 0x59AE90 (thiscall, no argument; plain ret): if the frequency is not set yet (the DWORD at 0xA32CF0), it calls the original
     * frequency setup 0x59AEC0; then start and total become 0. Returns this (eax). mark, ring and count are not touched. */
    PerfTimer *InitCounters();

    /* 0x59B050 (thiscall, no argument; plain ret): start = the counter now (QueryPerformanceCounter writes it in place); count
     * becomes 0. Returns the BOOL of QueryPerformanceCounter (eax, left over from the call). */
    int32_t Reset();

    /* 0x59B070 (thiscall, no argument; plain ret; the function ends in the call): mark = the counter now. Returns the BOOL of
     * QueryPerformanceCounter (eax). */
    int32_t Mark();

    /* 0x59B080 (thiscall, no argument; plain ret): sample = the counter now; lap = sample - mark goes into total and into
     * ring[count & 15]; count is incremented. Returns the new count (eax). mark is not moved. */
    uint32_t AddSinceMark();

    /* 0x59B0D0 (thiscall, no argument; plain ret; x87 in the original): the mean lap in milliseconds (0.0 when no lap was taken). */
    double AverageLapMs() const;

    /* 0x59B030 (thiscall, no argument; plain ret): the frequency setup 0x59AEC0 runs when its flag is 0, then Reset (0x59B050).
     * Returns this (eax). */
    PerfTimer *ResetAfterFrequencySetup();

    uint64_t start;
    uint64_t total;
    uint64_t mark;
    uint64_t sample;
    uint64_t ring[16];
    uint32_t count;
};

static_assert(offsetof(PerfTimer, start) == 0x00, "start");
static_assert(offsetof(PerfTimer, total) == 0x08, "total");
static_assert(offsetof(PerfTimer, mark) == 0x10, "mark");
static_assert(offsetof(PerfTimer, sample) == 0x18, "sample");
static_assert(offsetof(PerfTimer, ring) == 0x20, "ring");
static_assert(offsetof(PerfTimer, count) == 0xA0, "count");

}

util::PerfTimer *CC_THISCALL S4R_PerfTimer_InitCounters(util::PerfTimer *self); /* 0x59AE90 */
int32_t CC_THISCALL S4R_PerfTimer_Reset(util::PerfTimer *self); /* 0x59B050 */
int32_t CC_THISCALL S4R_PerfTimer_Mark(util::PerfTimer *self); /* 0x59B070 */
uint32_t CC_THISCALL S4R_PerfTimer_AddSinceMark(util::PerfTimer *self); /* 0x59B080 */
void CC_CDECL S4R_PerfTimer_SetupFrequency(); /* 0x59AEC0 */
double CC_THISCALL S4R_PerfTimer_AverageLapMs(util::PerfTimer *self); /* 0x59B0D0 (x87: st0) */
util::PerfTimer *CC_THISCALL S4R_PerfTimer_ResetAfterFrequencySetup(util::PerfTimer *self); /* 0x59B030 */
char *CC_THISCALL S4R_PerfTimer_LapSummaryText(util::PerfTimer *self); /* 0x59B110 (naked x87 body; returns s_lapSummaryText) */
char *CC_THISCALL S4R_PerfTimer_LapHistoryText(util::PerfTimer *self); /* 0x59B1B0 (naked x87 body; returns s_lapHistoryText) */

#endif
