/*
 * AttListDeclaration: the <!ATTLIST> declaration and its parts (guess; the owner class is not known).
 *
 *   0x58BD90 (thiscall, the owner in ecx, one argument: the reader; ret 4; bool in al; guess: ReadAttListDecl):
 *            false unless "<!ATTLIST" matches. Then SkipBlanks and a name are required (error 0x21), any number of
 *            AttDef (0x58BE80), SkipBlanks (result not tested), and '>' (error 0x21).
 *   0x58BE80 (thiscall, the owner in ecx, one argument: the reader; ret 4; bool in al; guess: ReadAttDef): SkipBlanks and a
 *            name, else the state is restored and false returned. Then SkipBlanks, AttType (0x58BF90), SkipBlanks and the default
 *            (0x58C340, not rebuilt); any failure there raises error 0x22.
 *   0x58BF90 (thiscall, the owner in ecx, one argument: the reader; ret 4; bool in al; guess: ReadAttType): one of the keywords
 *            CDATA, IDREFS, IDREF, ID, ENTITIES, ENTITY, NMTOKENS, NMTOKEN; else NOTATION (0x58C040), else an enumeration (0x58C1D0).
 *   0x58C040 (thiscall, the reader only; ret 4; bool in al; guess: ReadNotationType): "NOTATION", SkipBlanks, '(' (error 0x23),
 *            names separated by '|' and closed by ')' (error 0x23).
 *   0x58C1D0 (thiscall, the reader only; ret 4; bool in al; guess: ReadEnumeration): '(', names (Nmtoken, 0x58AEE0) separated by
 *            '|' and closed by ')' (error 0x24). False when '(' is missing.
 */
#ifndef S4R_IO_XML_ATTLISTDECLARATION_HPP
#define S4R_IO_XML_ATTLISTDECLARATION_HPP

#include "msvc6.h"
#include "io/TextLineReader.hpp"

namespace io {
namespace xml {

class AttListDeclaration {
public:
    /* 0x58BD90 (thiscall, the owner in ecx, one argument: the reader; ret 4; bool in al) */
    static bool ReadAttListDecl(void *owner, TextLineReader *reader);

    /* 0x58BE80 (thiscall, the owner in ecx, one argument: the reader; ret 4; bool in al) */
    static bool ReadAttDef(void *owner, TextLineReader *reader);

    /* 0x58BF90 (thiscall, the owner in ecx, one argument: the reader; ret 4; bool in al) */
    static bool ReadAttType(void *owner, TextLineReader *reader);

    /* 0x58C040 (thiscall, the owner unused, one argument: the reader; ret 4; bool in al) */
    static bool ReadNotationType(void *owner, TextLineReader *reader);

    /* 0x58C1D0 (thiscall, the owner unused, one argument: the reader; ret 4; bool in al) */
    static bool ReadEnumeration(void *owner, TextLineReader *reader);
};

/* the thunks: thiscall (the owner in ecx), one argument (the reader), ret 4; bool in al */
bool CC_THISCALL S4R_AttListDeclaration_ReadAttListDecl(void *owner, TextLineReader *reader);
bool CC_THISCALL S4R_AttListDeclaration_ReadAttDef(void *owner, TextLineReader *reader);
bool CC_THISCALL S4R_AttListDeclaration_ReadAttType(void *owner, TextLineReader *reader);
bool CC_THISCALL S4R_AttListDeclaration_ReadNotationType(void *owner, TextLineReader *reader);
bool CC_THISCALL S4R_AttListDeclaration_ReadEnumeration(void *owner, TextLineReader *reader);

} // namespace xml
} // namespace io

#endif
