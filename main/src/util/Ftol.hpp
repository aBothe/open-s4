/* util/Ftol.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_FTOL_HPP
#define S4R_FTOL_HPP

/* The game's _ftol (0x5B043E): truncates st(0) to an integer in eax and pops it. The rebuilt x87 code calls it
   through this pointer so that it rounds like the original:  "calll *%[ftol]" with [ftol] "m"(kFtol). */
inline void *const kFtol = (void *)EXE_ADDRESS(0x005B043E);

#endif
