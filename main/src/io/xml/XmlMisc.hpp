/*
 * XmlMisc: the Misc production of the XML reader (guess from the callers; the owner class is not known).
 *
 *   0x58B490 ReadMisc (thiscall, the owner in ecx, one argument: the reader; ret 4; SEH frame; bool in al, eax is not
 *            reproduced exactly): a comment ("<!--", 0x58CAF0) or a processing instruction ("<?", 0x58CCA0). The node
 *            is pushed into the owner's list (0x58F8A0, thiscall, one argument). When neither matches, SkipBlanks (0x58AD90)
 *            decides the result. Called in a loop by ReadRepeated (0x58B560, rebuilt as TextLineReader::ReadRepeated).
 *
 * Not rebuilt, called by their address: 0x58CAF0 (comment; cdecl, two arguments: the reader, the owner; returns the node),
 * 0x58CCA0 (processing instruction; same convention), 0x58F8A0 (the owner list's push; thiscall, one argument; ret 4).
 */
#ifndef S4R_IO_XML_XMLMISC_HPP
#define S4R_IO_XML_XMLMISC_HPP

#include "msvc6.h"
#include "io/TextLineReader.hpp"

namespace io {
namespace xml {

class XmlMisc {
public:
    /* 0x58B490 (thiscall, the owner in ecx, one argument: the reader; ret 4; bool in al) */
    static bool ReadMisc(void *owner, TextLineReader *reader);
};

/* thunk: thiscall (the owner in ecx), one stack argument (the reader), ret 4; the eax of the original is kept as the
 * result of the call (the value of eax is not exact after the list push; only al is meaningful) */
uint32_t CC_THISCALL S4R_XmlMisc_ReadMisc(void *owner, TextLineReader *reader); /* 0x58B490; ret 4 */

} // namespace xml
} // namespace io

#endif
