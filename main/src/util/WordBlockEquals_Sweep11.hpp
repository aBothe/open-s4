/* util/WordBlockEquals_Sweep11.hpp - a compare of two blocks of 21 words that no class owns (0x50DE40, cdecl).
   Definitions in WordBlockEquals_Sweep11.cpp. */
#ifndef S4R_UTIL_WORDBLOCKEQUALS_SWEEP11_HPP
#define S4R_UTIL_WORDBLOCKEQUALS_SWEEP11_HPP

#include "msvc6.h"

namespace util {
/* 0x50DE40 (cdecl, two stack arguments: the two word blocks; plain ret; returns al = 1 when all 0x15 words are equal).
   The original is a repe cmpsw; the result is the same as a word by word compare that stops at the first difference. */
bool WordsEqual21(const uint16_t *first, const uint16_t *second);
}

bool CC_CDECL S4R_WordsEqual21_50DE40(const uint16_t *first, const uint16_t *second); /* 0x50DE40 */

#endif
