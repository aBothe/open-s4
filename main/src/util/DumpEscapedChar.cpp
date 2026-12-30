/* util/DumpEscapedChar.cpp - the debug dump's char writer (0x40BAA0), see DumpEscapedChar.hpp */
#include "util/DumpEscapedChar.hpp"
#include "msvc6_crt.h"
#include "io/stream/TextWriter.hpp"

namespace util {

namespace {

/* the two digits of an escaped character, in lower case as a stream writes hex */
constexpr char kHexDigits[] = "0123456789abcdef";

/* the MSVCRT isprint (0x5C1740, cdecl, the char as an int, sign-extended like the original's movsx) */
bool IsPrint(char c)
{
    return crt_isprint(static_cast<int>(c)) != 0;
}

}

void *DumpEscapedChar(io::stream::TextWriter &os, char c, char delim)
{
    /* a backslash: two backslashes (the second write goes to the stream the first one returned) */
    if (c == '\\') {
        io::stream::TextWriter &first = os << '\\';
        io::stream::TextWriter &second = first << '\\';
        return &second;
    }

    if (IsPrint(c) && c != delim) {
        io::stream::TextWriter &written = os << c;
        return &written;
    }

    /* the escape: a backslash and the two hex digits */
    const uint8_t byte = static_cast<uint8_t>(c);
    os << '\\' << kHexDigits[byte >> 4] << kHexDigits[byte & 0xF];

    /* the original's eax here is the vtable pointer of its stream; a TextWriter has none, and no caller reads it */
    return &os;
}

}

void *CC_CDECL S4R_DumpEscapedChar(io::stream::TextWriter *stream, int c, int delim)
{
    void *const eax = util::DumpEscapedChar(*stream, static_cast<char>(c), static_cast<char>(delim));
    S4R_NO_TAIL_JUMP();
    return eax;
}
