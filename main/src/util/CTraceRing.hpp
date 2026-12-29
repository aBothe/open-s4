/* util/CTraceRing.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CTRACERING_HPP
#define S4R_CTRACERING_HPP

#include "msvc6.h"

/* CTraceRing.cpp */

/* One entry of a trace ring: a printf format and five values (0x18 bytes). The game writes the sync trace
   lines into it (CGameRun.cpp) and prints them when the game gets out of sync. */
namespace util {
struct STraceEntry {
    const char *format;
    unsigned    a, b, c, d, e;
};
}

/* The sync trace rings (RTTI none; the exe reaches them through the pointers at 0x65D588 and 0x65D58C, to 0x7B93F8 and
   0x7C5408): 0x800 entries in a ring. Variables of the rebuild (engine/MovedGlobals.cpp). */
namespace util {
struct CTraceRing {
    int         next;    /* the next entry to write; negative: off */
    int         stopped; /* where it was when it was stopped, negative: it was not */
    util::STraceEntry entries[0x800];

    /* the game's sync trace ring (0x7B93F8) */
    static CTraceRing &Instance() { return s_sync; }
    /* the second ring (0x7C5408); the AI's player evaluation writes into it (the name is a guess from that use) */
    static CTraceRing &Evaluation() { return s_evaluation; }

    util::STraceEntry *Next();          /* 0x41edd0 (ret 0): the entry at next, which then advances modulo 0x800; null when off */
    void Stop();                        /* 0x4f0710: stop writing and remember the position */
    void Reset();                       /* 0x4f06f0 (thiscall, no arguments; ret 0): next = 0 (on), stopped = -1, the 0x800 entries zeroed */
    void Dump(unsigned level, int unused); /* 0x4f0720: print the entries in order to the trace (ret 8) */

private:
    static CTraceRing s_sync;
    static CTraceRing s_evaluation;
};

inline CTraceRing CTraceRing::s_sync{};
inline CTraceRing CTraceRing::s_evaluation{};

static_assert(sizeof(CTraceRing) == 0xC008, "CTraceRing");
}

util::STraceEntry *CC_THISCALL S4R_CTraceRing_Next(util::CTraceRing *self);
void CC_THISCALL S4R_CTraceRing_Stop(util::CTraceRing *self);
void CC_THISCALL S4R_CTraceRing_Reset(util::CTraceRing *self); /* 0x4f06f0 */
void CC_THISCALL S4R_CTraceRing_Dump(util::CTraceRing *self, unsigned level, int unused);

#endif
