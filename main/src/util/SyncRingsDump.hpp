/* util/SyncRingsDump.hpp - the dump of both sync trace rings (0x481860, cdecl, no arguments; ret 0). The name is a guess from
 * the use: the function calls CTraceRing::Dump (0x4F0720, level 1) on the ring at 0x65D588 and then on the ring at 0x65D58C. */
#ifndef S4R_UTIL_SYNCRINGSDUMP_HPP
#define S4R_UTIL_SYNCRINGSDUMP_HPP

#include "msvc6.h"

/* hook entry of 0x481860 (cdecl, no arguments; ret 0) */
void CC_CDECL S4R_SyncRingsDump_481860();

#endif
