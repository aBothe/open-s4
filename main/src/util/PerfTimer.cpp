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
#define PERFTIMER_RING_MASK            0x0Fu

/* 0x59AE90 (thiscall; plain ret): the frequency setup 0x59AEC0 is called when the flag at 0xA32CF0 is 0 (cdecl, no argument). */
PerfTimer *PerfTimer::InitCounters()
{
    if (PERFTIMER_FREQUENCY_READY_FLAG == 0) {
        ((void (CC_CDECL *)())0x0059AEC0)();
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
