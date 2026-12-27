/* util/HexDigits.hpp - the hexadecimal digits of a positive number, written backwards into a buffer (0x5A1C50, a helper of
 * the text writer of the XML files; no class owns it).
 *
 * Original (cdecl, three stack arguments: the value, the buffer, its size; plain ret; returns eax = the cursor): the last
 * byte of the buffer is set to 0, then the digits of the value are written from the byte before it going down. Only a
 * value above zero gives digits; the cursor is the byte before the first digit (with no digits it is the byte at size - 2).
 */
#ifndef S4R_UTIL_HEXDIGITS_HPP
#define S4R_UTIL_HEXDIGITS_HPP

#include "msvc6.h"

namespace util {

/* 0x5A1C50 (cdecl, three stack arguments; plain ret; returns the cursor in eax) */
char *WriteHexDigitsBackward(int32_t value, char *buffer, int32_t size);

} // namespace util

/* hook entry (cdecl, three stack arguments; plain ret; returns eax) */
char *CC_CDECL S4R_WriteHexDigitsBackward(int32_t value, char *buffer, int32_t size); /* 0x5a1c50 */

#endif
