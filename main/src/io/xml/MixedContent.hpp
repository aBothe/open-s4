/*
 * MixedContent: the mixed content of an <!ELEMENT> content model (guess; the owner class is not known).
 *
 *   0x58BA50 (thiscall, the owner in ecx and not used, one argument: the reader; ret 4; bool in al; guess: ReadMixedContent):
 *            '(' #PCDATA, then ")*", or ')' alone, or '|' name (SkipBlanks, a name (0x58AE20, result not tested)) repeated up to
 *            ")*" (any '|' missing raises error 0x1E). A missing "(" or "#PCDATA" returns false (the state is restored after #PCDATA).
 */
#ifndef S4R_IO_XML_MIXEDCONTENT_HPP
#define S4R_IO_XML_MIXEDCONTENT_HPP

#include "msvc6.h"
#include "io/TextLineReader.hpp"

namespace io {
namespace xml {

class MixedContent {
public:
    /* 0x58BA50 (thiscall, the owner in ecx and not used, one argument: the reader; ret 4; bool in al) */
    static bool ReadMixedContent(void *owner, TextLineReader *reader);
};

/* the thunk of 0x58BA50: thiscall (the owner in ecx), one argument (the reader), ret 4; bool in al */
bool CC_THISCALL S4R_MixedContent_ReadMixedContent(void *owner, TextLineReader *reader);

} // namespace xml
} // namespace io

#endif
