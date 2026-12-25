/*
 * EntityValue: the quoted value of an entity declaration (guess; the owner class is not known).
 *
 *   0x58C7B0 (thiscall, the owner in ecx, one argument: the reader; ret 4; bool in al; SEH frame; guess: ReadEntityValue):
 *            false (with the character stepped back) unless the next character is a quote (' or "). Then the characters up to
 *            the same quote are read. A '%' calls the parameter entity reference (0x58B6F0; false raises error 6), a '&' reads a
 *            reference through 0x58DB90 (cdecl: the reader, the document's owner list; null raises error 6) and deletes the node
 *            it returns, a NUL raises error 1 and other control characters (except tab, LF, CR and blanks) raise error 2.
 *            The dispatch character is taken once: its value is not updated by the default branch, so the loop tests the
 *            same character again (the original's behavior, reproduced as it is).
 *
 * Callees (called by their address, not rebuilt here): 0x58DB90 (cdecl; the reader, the owner list; returns a node or null).
 */
#ifndef S4R_IO_XML_ENTITYVALUE_HPP
#define S4R_IO_XML_ENTITYVALUE_HPP

#include "msvc6.h"
#include "io/TextLineReader.hpp"

namespace io {
namespace xml {

class EntityValue {
public:
    /* 0x58C7B0 (thiscall, the owner in ecx, one argument: the reader; ret 4; bool in al) */
    static bool Read(void *owner, TextLineReader *reader);
};

/* the thunk of 0x58C7B0: thiscall (the owner in ecx), one argument (the reader), ret 4; bool in al */
bool CC_THISCALL S4R_EntityValue_Read(void *owner, TextLineReader *reader);

} // namespace xml
} // namespace io

#endif
