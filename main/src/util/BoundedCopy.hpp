/* util/BoundedCopy.hpp - part of the address map of S4_Main.exe, see s4.h
 * The bounded string copies of the game: at most n-1 units are copied, the copy stops at the first zero unit, and the
 * destination is always terminated. Nothing is written when the destination is null or n is zero. The class name is a
 * guess (no name in the game). */
#ifndef S4R_UTIL_BOUNDEDCOPY_HPP
#define S4R_UTIL_BOUNDEDCOPY_HPP

#include "msvc6.h"

namespace util {

class BoundedCopy {
public:
    /* 0x4F0D10 (cdecl, three stack arguments; plain ret): byte units; returns dst */
    static char *Chars(char *dst, const char *src, uint32_t n);
    /* 0x4F0D60 (cdecl, three stack arguments; plain ret): 16-bit units; returns dst */
    static uint16_t *Words(uint16_t *dst, const uint16_t *src, uint32_t n);
};

} /* namespace util */

/* hook entries (cdecl, plain ret; they return the destination in eax) */
char *CC_CDECL S4R_BoundedCopy_Chars(char *dst, const char *src, uint32_t n);      /* 0x4f0d10 */
uint16_t *CC_CDECL S4R_BoundedCopy_Words(uint16_t *dst, const uint16_t *src, uint32_t n); /* 0x4f0d60 */

#endif
