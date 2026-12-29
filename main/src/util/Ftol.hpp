/* util/Ftol.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_FTOL_HPP
#define S4R_FTOL_HPP

#include "msvc6_imports.h"

/* MSVCRT's _ftol (the game's thunk is 0x5B043E): truncates st(0) to an integer in eax and pops it. The rebuilt x87 code calls it
   through this pointer so that it rounds like the original:  "calll *%[ftol]" with [ftol] "m"(kFtol). */
inline void *&kFtol = s4r_slot_crt_ftol;

#endif
