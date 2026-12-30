/* io/stream/ReadEscapedChar.hpp - 0x40BC30: bool ReadEscapedChar(istream &stream, char *out, bool skipWhitespace), cdecl (plain
 * ret). Reads one character of a text save. A plain character is stored in *out and the result is false. A backslash starts an
 * escape: "\\" stores a backslash, "\XY" with two hex digits stores the byte (X high nibble). The result is true for every
 * escape, also a broken one, which sets failbit and stores nothing. skipWhitespace false clears the skipws flag while the read
 * runs, so a space is read as a character. Implementation: io/stream/ReadEscapedChar.cpp. */
#ifndef S4R_IO_STREAM_READESCAPEDCHAR_HPP
#define S4R_IO_STREAM_READESCAPEDCHAR_HPP

#include "msvc6.h"
#include "io/stream/TextReader.hpp"

namespace io {
namespace stream {

/* istream >> char &: the operator of MSVCP60 (import 0x5C15A4), the stream is passed by reference */
void ReadCharFrom(io::stream::TextReader &stream, char *dest);

bool ReadEscapedChar(io::stream::TextReader &stream, char *out, bool skipWhitespace);

/* 0x40BC30 as a hook thunk (cdecl: stream, the destination, the flag; returns the escape flag in al) */
bool CC_CDECL S4R_ReadEscapedChar(io::stream::TextReader *stream, char *out, bool skipWhitespace);

}
}

#endif
