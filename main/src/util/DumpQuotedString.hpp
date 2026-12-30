/* util/DumpQuotedString.hpp - the debug dump's quoted writers of a string: a space, a double quote, the characters through
   util::DumpEscapedChar (the delimiter is the double quote), a double quote and a space. Both are cdecl with plain ret 0.
   The result is the eax of the original: the stream returned by the last operator<< (the stream object). Callers of the
   original do not read it, but the hook keeps it. */
#ifndef S4R_UTIL_DUMPQUOTEDSTRING_HPP
#define S4R_UTIL_DUMPQUOTEDSTRING_HPP

#include "msvc6.h"
#include "io/stream/TextWriter.hpp"

namespace util {

/* 0x40BBC0 (cdecl, two stack arguments: the stream, the std::string; ret 0). The characters are the string's length
   (its len field), read from its buffer; a null buffer gives the byte 0 of MSVCP60's _Nullstr for every character. */
void *DumpQuotedString(io::stream::TextWriter &os, const msvc6::MsvcString &text);

/* 0x40BB60 (cdecl, two stack arguments: the stream, the char pointer by reference; ret 0). The characters are read up to the
   NUL byte, and the pointer is advanced past each one, so the caller's pointer ends at the NUL byte. */
void *DumpQuotedCString(io::stream::TextWriter &os, const char *&text);

}

/* 0x40BBC0 as a hook thunk (cdecl; ret 0; returns the eax of the original) */
void *CC_CDECL S4R_DumpQuotedString(io::stream::TextWriter *stream, const msvc6::MsvcString *text);

/* 0x40BB60 as a hook thunk (cdecl; ret 0; the char pointer's address is the second argument; returns the eax of the original) */
void *CC_CDECL S4R_DumpQuotedCString(io::stream::TextWriter *stream, const char **text);

#endif
