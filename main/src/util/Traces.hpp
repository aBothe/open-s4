/* Traces.hpp - the game's trace functions */
#pragma once

#include "msvc6.h"

/* startup.cpp */
extern "C" void CC_CDECL S4R_Trace(const char *fmt, ...);                                    /* 0x4f69b0 */
extern "C" void CC_CDECL S4R_TraceLevel(int level, const char *fmt, ...);                    /* 0x47fa70 */
