/* util/DumpEscapedChar.hpp - the char writer of the debug dump (the original's 0x40BAA0), used for the bytes of the mine's table */
#ifndef S4R_DUMP_ESCAPED_CHAR_HPP
#define S4R_DUMP_ESCAPED_CHAR_HPP

#include "msvc6.h"
#include "io/stream/TextWriter.hpp"

namespace util {

/* 0x40BAA0 (cdecl, three stack arguments: the stream, the char, the delimiter; ret 0). A backslash is written twice. A printable
   char (isprint through the MSVCRT import 0x5C1740) that is not the delimiter is written as it is. Any other char is written as a
   backslash and its two hex digits (the high nibble, then the low one), in lower case.
   The return value is the writer on every path. The three call sites of the original (0x40BB90, 0x40BC01, 0x434F61) do
   not read eax after the call. */
void *DumpEscapedChar(io::stream::TextWriter &os, char c, char delim);

}

/* 0x40BAA0 (cdecl, three stack arguments; ret 0): the hook of util::DumpEscapedChar, the eax of the original is returned */
void *CC_CDECL S4R_DumpEscapedChar(io::stream::TextWriter *stream, int c, int delim);

#endif
