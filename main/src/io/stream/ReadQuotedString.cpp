/* io/stream/ReadQuotedString.cpp - 0x40BD60 (cdecl: istream &, std::string &; plain ret), the quoted string reader of the text
 * saves. The listing reads the quote, clears the string (the empty literal at 0x6829c4 through _Grow), then loops: stop when the
 * stream has failed, read one escaped character, stop at an unescaped quote, else append the character. The string's own
 * functions are MSVCP60's (_Grow, _Copy, _Xlen, npos), called through their imports as the listing does. */
#include "s4.h"
#include "msvc6.h"
#include "msvc6_msvcp.h"
#include "msvc6_string.h"
#include "io/stream/BasicIos.hpp"
#include "io/stream/ReadEscapedChar.hpp"
#include "io/stream/ReadQuotedString.hpp"

namespace io {
namespace stream {

namespace {

/* std::string::push_back(ch) as the listing inlines it. The listing's branches for a new length of 0 are not reached: the
 * checks below keep the size under npos - 1, so the new length is never 0. */
void PushBack(msvc6::MsvcString &s, char ch)
{
    const unsigned size = s.len;
    if (*msvcp_string_npos - size <= 1)
        msvcp_xlen();
    const unsigned newSize = size + 1;
    if (newSize > 0xFFFFFFFDu)
        msvcp_xlen();

    /* the buffer's reference count is the byte before it: a count other than 0 and 0xFF means the buffer is shared, and a
     * shared buffer is copied first. An unshared buffer is copied only when its capacity is too small. */
    const bool shared = s.ptr != nullptr
                     && static_cast<uint8_t>(s.ptr[-1]) != 0
                     && static_cast<uint8_t>(s.ptr[-1]) != 0xFF;
    if (shared || s.res < newSize)
        msvcp_string_copy_buffer(&s, newSize); /* _Copy(newSize) */

    s.ptr[size] = ch;
    s.len = newSize;
    s.ptr[newSize] = 0;
}

}

void ReadQuotedString(msvc6::IStream &stream, msvc6::MsvcString &out)
{
    char c = 0;
    ReadCharFrom(stream, &c);
    if (c != '"') {
        BasicIos::Of(stream).SetFailure();
        return;
    }

    /* out = "": the empty literal (length 0). A failed _Grow leaves out as it is, as in the listing. */
    if (msvcp_string_grow(&out, 0, true)) {
        out.len = 0;
        out.ptr[0] = 0;
    }

    for (;;) {
        /* the loop ends when the stream has failed (iostate bits badbit or failbit) */
        if (BasicIos::Of(stream).state & 6)
            return;
        const bool escaped = ReadEscapedChar(stream, &c, false); /* skipws off: spaces inside the quotes are kept */
        if (!escaped && c == '"')
            return;
        PushBack(out, c);
    }
}

}
}

/* 0x40BD60 as a hook thunk */
namespace io {
namespace stream {

void CC_CDECL S4R_ReadQuotedString(msvc6::IStream *stream, msvc6::MsvcString *out)
{
    ReadQuotedString(*stream, *out);
    S4R_NO_TAIL_JUMP();
}

}
}
