/* util/FloatPairFunctions.hpp - two float helpers of S4_Main.exe that no class owns (a scan of the exe for direct calls and stored
   pointers finds no caller). Both are naked: the body is the listing copied instruction by instruction, because the x87 values
   (80-bit intermediates, the result left in st0) must match the original. The definitions are in FloatPairFunctions.cpp. */
#ifndef S4R_UTIL_FLOATPAIRFUNCTIONS_HPP
#define S4R_UTIL_FLOATPAIRFUNCTIONS_HPP

#include "msvc6.h"

/* 0x51BB20 (cdecl, two stack arguments a, b; plain ret; returns eax): a sign code of a + b and a - b against 0.0 (0x5C5168). */
CC_CDECL int32_t S4R_FloatPairSignCode(float a, float b);

/* 0x51BCD0 (cdecl, two stack arguments a, b; plain ret; returns st0): the float twin of game::map::HexDistance (0x51BCA0): the
   (truncated) integers of a and b are compared by sign; the sum of the magnitudes when the signs differ, else the larger magnitude. */
CC_CDECL float S4R_HexDistanceFloat(float dx, float dy);

#endif
