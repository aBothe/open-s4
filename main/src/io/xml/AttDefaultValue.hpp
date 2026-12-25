/*
 * AttDefaultValue: the default part of an attribute definition (guess; the owner class is not known).
 *
 *   0x58C340 Read (thiscall; the owner in ecx is not used; one argument: the reader; ret 4; bool in al; SEH frame):
 *            "#REQUIRED" or "#IMPLIED" is true at once. "#FIXED" is followed by blanks (error 0x25 when they are missing).
 *            Then an empty string is built, a list object is built from it (the owner list of the document, 0xA32A60, and
 *            the string as its name: 0x58F6E0, the vtable 0x604D30 written after it), the string is released, the quoted
 *            default value is read by the list's member 0x58D9F0 (thiscall, the reader; ret 4), and the list is destroyed
 *            (0x58F740) on the normal path and on unwinding.
 *
 * Not rebuilt, called by their address: 0x58D9F0 (quoted value of the list's member; thiscall, ret 4).
 */
#ifndef S4R_IO_XML_ATTDEFAULTVALUE_HPP
#define S4R_IO_XML_ATTDEFAULTVALUE_HPP

#include "msvc6.h"
#include "io/TextLineReader.hpp"

namespace io {
namespace xml {

class AttDefaultValue {
public:
    /* 0x58C340 (thiscall; the owner in ecx is not used; one argument: the reader; ret 4; bool in al) */
    static bool Read(TextLineReader *reader);
};

/* thunk: thiscall (the owner in ecx, not used), one argument (the reader), ret 4; bool in al */
bool CC_THISCALL S4R_AttDefaultValue_Read(void *unusedOwner, TextLineReader *reader); /* 0x58C340; ret 4 */

} // namespace xml
} // namespace io

#endif
