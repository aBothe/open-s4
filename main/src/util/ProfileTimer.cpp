/**
 * @file ProfileTimer.cpp
 * @brief util::ProfileTimer (ProfileTimer.hpp): the timer of the Debug.Profile* functions
 * @details
 *   `Start` (0x59AEF0) and `Stop` (0x59AF10) are thiscall with plain ret. The counter reads are QueryPerformanceCounter, the tick
 *   counts GetTickCount. `Init` (0x59AE90) and `Report` (0x59AF90) are the original's: `Init` is PerfTimer's InitCounters, called by
 *   its address; `Report` is x87 code and is not rebuilt.
 */

#include "s4.h"
#include "engine/WinApi.hpp"
#include "util/ProfileTimer.hpp"
#include "util/PerfTimer.hpp"

namespace util {

/* 0x59AE90 (thiscall; plain ret): the original's InitCounters, which zeroes the first two QWORDs and returns this */
ProfileTimer *ProfileTimer::Init()
{
    /* the same memory as PerfTimer's InitCounters sees it (the first two QWORDs), passed as the original does */
    return reinterpret_cast<ProfileTimer *>(S4R_PerfTimer_InitCounters(reinterpret_cast<util::PerfTimer *>(this)));
}

/* 0x59AEF0 (thiscall; plain ret): the tick count first, then the counter (QueryPerformanceCounter writes start in place) */
void ProfileTimer::Start()
{
    startTick = engine::winapi::kernel32::GetTickCount();
    QueryPerformanceCounter(reinterpret_cast<LARGE_INTEGER *>(&start));
}

/* 0x59AF10 (thiscall; plain ret): the counter into end, then the tick count */
void ProfileTimer::Stop()
{
    QueryPerformanceCounter(reinterpret_cast<LARGE_INTEGER *>(&end));
    endTick = engine::winapi::kernel32::GetTickCount();
}

/* 0x59AF90 (thiscall, two stack arguments; ret 8): the original's report, called by its address; eax is the text */
const char *ProfileTimer::Report(uint32_t first, uint32_t second)
{
    using ReportFn = const char *(CC_THISCALL *)(ProfileTimer *, uint32_t, uint32_t);
    return reinterpret_cast<ReportFn>(static_cast<uintptr_t>(0x0059AF90u))(this, first, second);
}

} /* namespace util */
