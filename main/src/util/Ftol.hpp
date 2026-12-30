/* util/Ftol.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_FTOL_HPP
#define S4R_FTOL_HPP

#include "crt/Msvcrt.hpp"

/* MSVCRT's _ftol (the game's thunk is 0x5B043E, here crt/Ftol.cpp): truncates st(0) to an integer in eax and pops it. The
   rebuilt x87 code calls it through this pointer:  "calll *%[ftol]" with [ftol] "m"(kFtol). */
inline void *kFtol = reinterpret_cast<void *>(&S4R_Ftol);

/* MSVCRT's _CIpow for the exponents the game uses (crt/Power.cpp), called the same way */
inline void *kCIpow = reinterpret_cast<void *>(&S4R_CIpowInteger);

#endif
