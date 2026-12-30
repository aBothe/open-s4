/* io/stream/ReadQuotedString.hpp - 0x40BD60: void ReadQuotedString(istream &stream, std::string &out), cdecl (plain ret). Reads a
 * string in quotes from a text save into out: the opening quote, then the characters up to the closing quote, with the escapes
 * of io/stream/ReadEscapedChar.hpp. A stream that does not start with a quote gets failbit and out is not changed. out is
 * cleared first. Implementation: io/stream/ReadQuotedString.cpp. */
#ifndef S4R_IO_STREAM_READQUOTEDSTRING_HPP
#define S4R_IO_STREAM_READQUOTEDSTRING_HPP

#include "msvc6.h"
#include "io/stream/TextReader.hpp"
#include "msvc6_string.h"

namespace io {
namespace stream {

void ReadQuotedString(io::stream::TextReader &stream, msvc6::MsvcString &out);

/* 0x40BD60 as a hook thunk (cdecl: stream, the string) */
void CC_CDECL S4R_ReadQuotedString(io::stream::TextReader *stream, msvc6::MsvcString *out);

}
}

#endif
