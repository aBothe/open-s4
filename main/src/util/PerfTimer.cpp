/**
 * @file PerfTimer.cpp
 * @brief util::PerfTimer (PerfTimer.hpp): the performance-counter timer of the frame statistics
 * @details
 *   `InitCounters` (0x59AE90), `Reset` (0x59B050), `Mark` (0x59B070) and `AddSinceMark` (0x59B080), all thiscall with
 *   plain ret. The counter reads are QueryPerformanceCounter (the original calls it through its import; the same function).
 *   The x87 parts of the timer are not ported (see the header).
 */

/* util/PerfTimer.cpp - see PerfTimer.hpp. */
#include "msvc6.h"
#include "util/PerfTimer.hpp"

namespace util {

#define PERFTIMER_FREQUENCY_READY_FLAG GAME_VAR(uint32_t, 0x00A32CF0)
#define PERFTIMER_FREQUENCY            GAME_VAR(int64_t, 0x00A32BC0)
#define PERFTIMER_MS_PER_TICK          GAME_VAR(double, 0x00A32CC8)
#define PERFTIMER_RING_MASK            0x0Fu

/* 0x59AEC0 (cdecl, no arguments; plain ret): the flag at 0xA32CF0 is set, QueryPerformanceFrequency writes the frequency into
 * 0xA32BC0, and the milliseconds per tick go to 0xA32CC8: (1.0 / frequency) * 1000.0. The original does this in x87 (fild, fdivr,
 * fmul, fstp); the x87 control word of Win32 keeps 53-bit precision, so the double operations give the same bits. */
void SetupFrequency()
{
    PERFTIMER_FREQUENCY_READY_FLAG = 1;
    QueryPerformanceFrequency(reinterpret_cast<LARGE_INTEGER *>(&PERFTIMER_FREQUENCY));
    PERFTIMER_MS_PER_TICK = (1.0 / static_cast<double>(PERFTIMER_FREQUENCY)) * 1000.0;
}

/* 0x59AE90 (thiscall; plain ret): the frequency setup is called when the flag at 0xA32CF0 is 0. */
PerfTimer *PerfTimer::InitCounters()
{
    if (PERFTIMER_FREQUENCY_READY_FLAG == 0) {
        SetupFrequency();
    }
    start = 0;
    total = 0;
    return this;
}

/* 0x59B050 (thiscall; plain ret): the counter is written into start, then count is cleared. eax keeps the BOOL. */
int32_t PerfTimer::Reset()
{
    const BOOL ok = QueryPerformanceCounter(reinterpret_cast<LARGE_INTEGER *>(&start));
    count = 0;
    return static_cast<int32_t>(ok);
}

/* 0x59B070 (thiscall; plain ret; the last instruction is the call): the counter is written into mark. */
int32_t PerfTimer::Mark()
{
    return static_cast<int32_t>(QueryPerformanceCounter(reinterpret_cast<LARGE_INTEGER *>(&mark)));
}

/* 0x59B080 (thiscall; plain ret): the lap since mark goes into total and into the ring slot of the count; the new count is
 * returned in eax. */
uint32_t PerfTimer::AddSinceMark()
{
    QueryPerformanceCounter(reinterpret_cast<LARGE_INTEGER *>(&sample));
    const uint64_t lap = sample - mark;
    total += lap;
    ring[count & PERFTIMER_RING_MASK] = lap;
    count = count + 1u;
    return count;
}

}

/* 0x59AEC0 (cdecl, no arguments; plain ret) */
void CC_CDECL S4R_PerfTimer_SetupFrequency()
{
    util::SetupFrequency();
    S4R_NO_TAIL_JUMP();
}

/* 0x59AE90 */
util::PerfTimer *CC_THISCALL S4R_PerfTimer_InitCounters(util::PerfTimer *self)
{
    util::PerfTimer *const result = self->InitCounters();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x59B050 */
int32_t CC_THISCALL S4R_PerfTimer_Reset(util::PerfTimer *self)
{
    const int32_t result = self->Reset();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x59B070 */
int32_t CC_THISCALL S4R_PerfTimer_Mark(util::PerfTimer *self)
{
    const int32_t result = self->Mark();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x59B080 */
uint32_t CC_THISCALL S4R_PerfTimer_AddSinceMark(util::PerfTimer *self)
{
    const uint32_t result = self->AddSinceMark();
    S4R_NO_TAIL_JUMP();
    return result;
}
