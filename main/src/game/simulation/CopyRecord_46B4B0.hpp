/* game/simulation/CopyRecord_46B4B0.hpp - 0x46B4B0 (thiscall: the destination in ecx, the source as the one stack argument; ret 4;
   returns the destination in eax). The owner class is unknown: the name is a guess. It copies the bytes 4 to 0x15 of a 0x16-byte record. */
#ifndef S4R_COPYRECORD_46B4B0_HPP
#define S4R_COPYRECORD_46B4B0_HPP

#include "s4.h"
#include "msvc6.h"

/* 0x46B4B0 (thiscall, one stack argument: the source record; ret 4): copies the bytes 4 to 0x15 of the source into the destination */
void *CC_THISCALL S4R_CopyRecord_46B4B0(void *dst, const void *src);

#endif
