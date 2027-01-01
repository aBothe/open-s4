/**
 * @file CTraceRing.cpp
 * @brief util::CTraceRing: the sync trace rings
 * @details
 *   The sync trace rings: Next (0x41EDD0), Stop (0x4F0710), Reset (0x4F06F0) and Dump (0x4F0720).
 */

/* CTraceRing.cpp - the sync trace rings (CTraceRing) */
#include "msvc6.h"
#include "game/CGameSettings.hpp"
#include "util/CTraceRing.hpp"
#include "BBSupportImports.h"
#include "msvc6_crt.h"

using util::CTraceRing;
using util::STraceEntry;


static_assert(sizeof(STraceEntry) == 0x18, "STraceEntry");
static_assert(offsetof(CTraceRing, entries) == 8, "CTraceRing layout");

/* 0x41EDD0 (thiscall, no arguments; ret 0): the entry at next (null when next is negative, i.e. tracing is off), then next
   advances modulo 0x800 */
STraceEntry *CTraceRing::Next()
{
    const int index = next;
    if (index < 0)
        return nullptr;
    next = (index + 1) & 0x7FF;
    return &entries[index];
}

/* 0x4F0710 */
void CTraceRing::Stop()
{
    if (next >= 0) {
        stopped = next;
        next    = -1;
    }
}

/* 0x4F06F0 (thiscall, no arguments; ret 0): the object is reset. The original stores 0 in next, -1 in stopped and zeroes the
   0x3000 dwords from +8 (the 0x800 entries, 0xC000 bytes; the size of the object is 0xC008). */
void CTraceRing::Reset()
{
    next    = 0;
    stopped = -1;
    __builtin_memset(entries, 0, sizeof entries);
}
static_assert(sizeof(CTraceRing) == 0xC008, "CTraceRing is 0xC008 bytes");

/* 0x4F0720: from the oldest entry to the newest: when the last entry has been written the ring is full and
   the oldest follows the newest */
void CTraceRing::Dump(unsigned level, int)
{
    int pos = stopped;
    if (pos < 0) {
        pos = next;
        if (pos < 0)
            return;
    }
    if (entries[0].format == NULL)
        return;
    char buf[0x400];
    __builtin_memset(buf, 0, sizeof buf);
    int start[2], end[2];
    if (entries[0x7FF].format != NULL) {
        start[0] = pos;
        end[0]   = 0x800;
        start[1] = 0;
        end[1]   = pos;
    } else {
        start[0] = 0;
        end[0]   = pos;
        start[1] = 0;
        end[1]   = 0;
    }
    for (int pass = 0; pass < 2; pass++) {
        for (int i = start[pass]; i < end[pass]; i++) {
            const STraceEntry &e = entries[i];
            if (!e.format)
                continue;
            crt_snprintf(buf, 0x3FF, e.format, e.a, e.b, e.c, e.d, e.e);
            if (buf[0])
                BBSupportTracePrint(level, buf);
        }
    }
}

STraceEntry *CC_THISCALL S4R_CTraceRing_Next(util::CTraceRing *self) { return self->Next(); }
void CC_THISCALL S4R_CTraceRing_Stop(util::CTraceRing *self) { self->Stop(); }
void CC_THISCALL S4R_CTraceRing_Reset(util::CTraceRing *self) { self->Reset(); S4R_NO_TAIL_JUMP(); }
void CC_THISCALL S4R_CTraceRing_Dump(util::CTraceRing *self, unsigned level, int unused) { self->Dump(level, unused); }
