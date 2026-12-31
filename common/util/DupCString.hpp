/* util/DupCString.hpp - a copy of a C string on the game's heap (0x59F0B0, BaseLib helper; cdecl).
 * The copy is made with operator new, so the caller frees it with operator delete (0x5AFEF6). */
#ifndef S4R_DUPCSTRING_HPP
#define S4R_DUPCSTRING_HPP

#include "msvc6.h"

namespace util {

/* 0x59f0b0: strlen(s) + 1 bytes from operator new, the string copied with its terminator; NULL when the allocation fails */
char *DupCString(const char *s);

}

/* hook entry point (cdecl; the callee does not pop the argument) */
char *CC_CDECL S4R_DupCString(const char *s);

#endif
