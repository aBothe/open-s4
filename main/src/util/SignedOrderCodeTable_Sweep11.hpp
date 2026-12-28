/* util/SignedOrderCodeTable_Sweep11.hpp - a signed order code of two values, looked up in an 8-byte table of the exe at
   0x5F7FF8 (0x51BA90, cdecl). No class owns it; the table's meaning is not known, so the names are guesses from the code.
   Definitions in SignedOrderCodeTable_Sweep11.cpp. */
#ifndef S4R_UTIL_SIGNEDORDERCODETABLE_SWEEP11_HPP
#define S4R_UTIL_SIGNEDORDERCODETABLE_SWEEP11_HPP

#include "msvc6.h"

namespace util {
/* 0x51BA90 (cdecl, two stack arguments a, b; plain ret; returns eax = the table byte with the zero-extended index
   4 * (b < 0) + 2 * (a <= 0) + (a <= b), signed compares). */
uint32_t SignedOrderCodeByte(int32_t a, int32_t b);
}

uint32_t CC_CDECL S4R_SignedOrderCodeByte_51BA90(int32_t a, int32_t b); /* 0x51BA90 */

#endif
