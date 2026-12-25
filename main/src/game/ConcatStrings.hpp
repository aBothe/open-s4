/* game/ConcatStrings.hpp - a free function of the game's code (the owner class is unknown; the name says what it does).
 *
 * 0x581A40 (cdecl: the out string, then the two operands by pointer; ret 0; eax = out): out = left + right, built the way
 * the original does it: a temporary from std::operator+ (0x5B00C4), copied into out (allocator byte, then assign of the
 * whole temporary) and released.
 */
#ifndef S4R_GAME_CONCATSTRINGS_HPP
#define S4R_GAME_CONCATSTRINGS_HPP

#include "msvc6.h"
#include "msvc6_string.h"

/* 0x581A40 (cdecl, three stack arguments, ret 0; returns out) */
msvc6::MsvcString *CC_CDECL ConcatStringsCopy(msvc6::MsvcString *out, const msvc6::MsvcString *left, const msvc6::MsvcString *right);

/* hook thunk: 0x581A40 */
msvc6::MsvcString *CC_CDECL S4R_ConcatStrings_581A40(msvc6::MsvcString *out, const msvc6::MsvcString *left, const msvc6::MsvcString *right);

#endif
