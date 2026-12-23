/* util/DumpEscapedChar.hpp - the char writer of the debug dump (the original's 0x40BAA0), used for the bytes of the mine's table */
#ifndef S4R_DUMP_ESCAPED_CHAR_HPP
#define S4R_DUMP_ESCAPED_CHAR_HPP

#include "msvc6.h"
#include "msvc6_stream.h"

namespace util {

/* 0x40BAA0 (cdecl, three stack arguments: the stream, the char, the delimiter; ret 0). A backslash is written twice. A printable
   char (isprint through the MSVCRT import 0x5C1740) that is not the delimiter is written as it is. Any other char is written as a
   backslash and its two hex digits (the high nibble, then the low one), the stream's format flags are set to hex for those two
   digits and then restored to the value they had before the backslash, with bit 0x8000 cleared.
   The return value is the eax of the original: the stream on the first two paths, and on the escape path the stream's vtable
   pointer (the dword at its start, read after the last write). The three call sites of the original (0x40BB90, 0x40BC01,
   0x434F61) do not read eax after the call. */
void *DumpEscapedChar(msvc6::OStream &os, char c, char delim);

}

/* 0x40BAA0 (cdecl, three stack arguments; ret 0): the hook of util::DumpEscapedChar, the eax of the original is returned */
void *CC_CDECL S4R_DumpEscapedChar(msvc6::OStream *stream, int c, int delim);

#endif
