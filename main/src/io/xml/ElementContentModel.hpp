/*
 * ElementContentModel: the parsers of the content model of an <!ELEMENT> declaration (guess; the owner class is not known).
 *
 *   0x58B8C0 ReadMarkupDecl (thiscall, the owner in ecx, one argument: the reader; ret 4; bool in al; guess: a dispatcher over
 *            the declaration kinds: ELEMENT (0x58B910, not rebuilt, SEH frame), then 0x58BD90, 0x58C4C0 and 0x58C8F0, not rebuilt)
 *   0x58BA00 ReadContentSpec (thiscall, the owner in ecx, one argument: the reader; ret 4; bool in al): EMPTY, ANY, a mixed
 *            content (0x58BA50, not rebuilt), or a group with a suffix (ReadGroupWithSuffix)
 *   0x58BBB0 ReadGroupWithSuffix (thiscall, the owner in ecx, one argument: the reader; ret 4; bool in al): a group, then an
 *            optional occurrence suffix '*', '+' or '?'
 *   0x58BBF0 ReadGroup (thiscall, the owner in ecx, two arguments: the reader and an argument the body never reads; ret 8;
 *            bool in al): '(' content particles separated by one kind of separator, up to ')'
 *
 * Not rebuilt yet, called by their address: 0x58BA50 (mixed content), 0x58BC90 (content particle), 0x58BD90, 0x58C4C0,
 * 0x58C8F0 (other declaration kinds), 0x58B910 (ELEMENT declaration with an SEH frame).
 */
#ifndef S4R_IO_XML_ELEMENTCONTENTMODEL_HPP
#define S4R_IO_XML_ELEMENTCONTENTMODEL_HPP

#include "msvc6.h"
#include "io/TextLineReader.hpp"

namespace io {
namespace xml {

class ElementContentModel {
public:
    /* 0x58B8C0 (thiscall, the owner in ecx, one argument: the reader; ret 4; bool in al; guess: ReadMarkupDecl) */
    static bool ReadMarkupDecl(void *owner, TextLineReader *reader);

    /* 0x58BA00 (thiscall, the owner in ecx, one argument: the reader; ret 4; bool in al; guess: ReadContentSpec) */
    static bool ReadContentSpec(void *owner, TextLineReader *reader);

    /* 0x58BBB0 (thiscall, the owner in ecx, one argument: the reader; ret 4; bool in al; guess: ReadGroupWithSuffix) */
    static bool ReadGroupWithSuffix(void *owner, TextLineReader *reader);

    /* 0x58BBF0 (thiscall, the owner in ecx, two arguments: the reader and an unused argument; ret 8; bool in al; guess: ReadGroup).
     * Fails (false) when the group does not start with '('; any malformed group raises a parse error through RaiseError. */
    static bool ReadGroup(void *owner, TextLineReader *reader);

    /* 0x58B910 (thiscall, the owner in ecx, one argument: the reader; ret 4; bool in al; guess: ReadElementDecl): the <!ELEMENT
     * keyword, a blank, a name (ReadName, 0x58AE20), a blank, the content spec (ReadContentSpec), a blank and '>'. Any failed step
     * raises error 0x1D. The name is released on every path (its SEH frame of the original). */
    static bool ReadElementDecl(void *owner, TextLineReader *reader);
};

/* thunks: thiscall (the owner in ecx) with the original stack arguments; bool in al */
bool CC_THISCALL S4R_ElementContentModel_ReadElementDecl(void *owner, TextLineReader *reader); /* 0x58B910; ret 4 */
bool CC_THISCALL S4R_ElementContentModel_ReadMarkupDecl(void *owner, TextLineReader *reader);
bool CC_THISCALL S4R_ElementContentModel_ReadContentSpec(void *owner, TextLineReader *reader);
bool CC_THISCALL S4R_ElementContentModel_ReadGroupWithSuffix(void *owner, TextLineReader *reader);
bool CC_THISCALL S4R_ElementContentModel_ReadGroup(void *owner, TextLineReader *reader, uint32_t unused);

} // namespace xml
} // namespace io

#endif
