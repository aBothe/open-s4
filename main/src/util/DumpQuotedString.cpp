/* util/DumpQuotedString.cpp - the debug dump's quoted writers (0x40BBC0 and 0x40BB60), see DumpQuotedString.hpp */
#include "util/DumpQuotedString.hpp"
#include "util/DumpEscapedChar.hpp"

namespace util {

void *DumpQuotedString(io::stream::TextWriter &os, const msvc6::MsvcString &text)
{
    os << ' ' << '"';
    for (unsigned index = 0; index < text.len; ++index) {
        const char character = (text.ptr != nullptr) ? text.ptr[index] : '\0';
        DumpEscapedChar(os, character, '"');
    }
    io::stream::TextWriter &last = os << '"' << ' ';
    return &last;
}

void *DumpQuotedCString(io::stream::TextWriter &os, const char *&text)
{
    os << ' ' << '"';
    while (*text != '\0') {
        DumpEscapedChar(os, *text, '"');
        ++text;
    }
    io::stream::TextWriter &last = os << '"' << ' ';
    return &last;
}

}

void *CC_CDECL S4R_DumpQuotedString(io::stream::TextWriter *stream, const msvc6::MsvcString *text)
{
    void *const eax = util::DumpQuotedString(*stream, *text);
    S4R_NO_TAIL_JUMP();
    return eax;
}

void *CC_CDECL S4R_DumpQuotedCString(io::stream::TextWriter *stream, const char **text)
{
    void *const eax = util::DumpQuotedCString(*stream, *text);
    S4R_NO_TAIL_JUMP();
    return eax;
}
