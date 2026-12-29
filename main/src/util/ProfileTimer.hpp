/* util/ProfileTimer.hpp - the timer of the Debug.Profile* functions (0x481880 ProfileCheckBuild, 0x481940 ProfileMiniMap). It is not
 * util::PerfTimer: the timer's own functions write a different layout. Start (0x59AEF0) takes the tick count into +0x10 and the
 * counter into +0x00; Stop (0x59AF10) takes the counter into +0x08 and the tick count into +0x14; the report (0x59AF90, x87, not
 * rebuilt) reads them. Init (0x59AE90) is the PerfTimer's InitCounters, called by address (it zeroes +0x00 and +0x08 and sets up the
 * frequency). The object is 0x18 bytes on the stack of its caller. The class name is a guess.
 */
#ifndef S4R_UTIL_PROFILETIMER_HPP
#define S4R_UTIL_PROFILETIMER_HPP

#include <stdint.h>
#include <stddef.h>

namespace util {

class ProfileTimer {
public:
    /* 0x59AE90 (thiscall, no argument; plain ret): the frequency setup when it is not ready, then start and end become 0.
     * Returns this (eax). The tick fields are not touched. */
    ProfileTimer *Init();

    /* 0x59AEF0 (thiscall, no argument; plain ret): startTick = GetTickCount(); the counter is written into start. */
    void Start();

    /* 0x59AF10 (thiscall, no argument; plain ret): the counter is written into end; endTick = GetTickCount(). */
    void Stop();

    /* 0x59AF30 (thiscall, no argument; plain ret; x87 in the original): the elapsed time in milliseconds, returned as a double.
     * The counter difference is used unless it disagrees with the tick difference by 1000 ms or more. Display only. */
    double ElapsedMs() const;

    /* 0x59AF90 (thiscall, two stack arguments: first, then second; ret 8; x87 code, not rebuilt, so it is called by address):
     * returns the text of the elapsed time (eax). The original is called with (0, 3) by both profile functions. */
    const char *Report(uint32_t first, uint32_t second);

    uint64_t start;      /* +0x00: the counter at Start */
    uint64_t end;        /* +0x08: the counter at Stop */
    uint32_t startTick;  /* +0x10: the tick count at Start */
    uint32_t endTick;    /* +0x14: the tick count at Stop */
};

static_assert(sizeof(ProfileTimer) == 0x18, "the profile timer is 0x18 bytes");
static_assert(offsetof(ProfileTimer, start) == 0x00, "start");
static_assert(offsetof(ProfileTimer, end) == 0x08, "end");
static_assert(offsetof(ProfileTimer, startTick) == 0x10, "startTick");
static_assert(offsetof(ProfileTimer, endTick) == 0x14, "endTick");

}

#endif
