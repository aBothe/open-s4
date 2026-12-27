/* util/TraceFormatted.hpp - the level 0 formatted trace of the game (0x4F6970); no class owns it, so it is a free function. */
#ifndef S4R_UTIL_TRACEFORMATTED_HPP
#define S4R_UTIL_TRACEFORMATTED_HPP

#include "msvc6.h"

/* hook thunk: 0x4F6970 (cdecl, a format and the arguments that follow it; plain ret, the caller cleans) */
void CC_CDECL S4R_TraceFormatted(const char *format, ...);

#endif
