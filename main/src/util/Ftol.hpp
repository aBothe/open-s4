/* util/Ftol.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_FTOL_HPP
#define S4R_FTOL_HPP

#include "crt/Msvcrt.hpp"

#include <stdint.h>

/* MSVCRT's _ftol (the game's thunk is 0x5B043E, here crt/Ftol.cpp): truncates st(0) to an integer in eax and pops it. The
   rebuilt x87 code calls it through this pointer:  "calll *%[ftol]" with [ftol] "m"(kFtol). */
inline void *kFtol = reinterpret_cast<void *>(&S4R_Ftol);

/* MSVCRT's _CIpow for the exponents the game uses (crt/Power.cpp), called the same way */
inline void *kCIpow = reinterpret_cast<void *>(&S4R_CIpowInteger);

namespace util {

/* What _ftol leaves in eax: the value truncated to 64 bits, its low dword (0 for a NaN or a value outside 64 bits). For
   C++ that stands for an x87 chain: the game runs with the x87 and SSE rounding both toward zero and 24 bit precision, so a
   step of the chain is static_cast<float>(static_cast<double>(a) op b) (an int or a double operand enters unrounded). */
inline int32_t TruncateToInt(double value) { return static_cast<int32_t>(static_cast<int64_t>(value)); }

} /* namespace util */

#endif
