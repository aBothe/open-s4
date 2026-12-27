/* util/DumpQuotedString.cpp - the debug dump's quoted writers (0x40BBC0 and 0x40BB60), see DumpQuotedString.hpp */
#include "util/DumpQuotedString.hpp"
#include "util/DumpEscapedChar.hpp"

namespace util {

void *DumpQuotedString(msvc6::OStream &os, const msvc6::MsvcString &text)
{
    os << ' ' << '"';
    for (unsigned index = 0; index < text.len; ++index) {
        const char character = (text.ptr != nullptr) ? text.ptr[index] : '\0';
        DumpEscapedChar(os, character, '"');
    }
    msvc6::OStream &last = os << '"' << ' ';
    return &last;
}

void *DumpQuotedCString(msvc6::OStream &os, const char *&text)
{
    os << ' ' << '"';
    while (*text != '\0') {
        DumpEscapedChar(os, *text, '"');
        ++text;
    }
    msvc6::OStream &last = os << '"' << ' ';
    return &last;
}

}

void *CC_CDECL S4R_DumpQuotedString(msvc6::OStream *stream, const msvc6::MsvcString *text)
{
    void *const eax = util::DumpQuotedString(*stream, *text);
    S4R_NO_TAIL_JUMP();
    return eax;
}

void *CC_CDECL S4R_DumpQuotedCString(msvc6::OStream *stream, const char **text)
{
    void *const eax = util::DumpQuotedCString(*stream, *text);
    S4R_NO_TAIL_JUMP();
    return eax;
}
