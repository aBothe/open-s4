/*
 * DocTypeDeclaration: the <!DOCTYPE> declaration (guess; the owner class is not known).
 *
 *   0x58B5A0 (thiscall, the owner in ecx, one argument: the reader; ret 4; bool in al; guess: ReadDocTypeDecl):
 *            false unless "<!DOCTYPE" matches. Then SkipBlanks (error 0x1A), a name (error 0x1A), SkipBlanks, the external id
 *            (ExternalId, when it matches, then SkipBlanks), an optional internal subset in '[' ']' of markup declarations
 *            (ReadMarkupDecl 0x58B8C0, or a parameter entity reference 0x58B6F0; any other content raises error 0x1A), then '>'
 *            (error 0x1A). Returns true.
 */
#ifndef S4R_IO_XML_DOCTYPEDECLARATION_HPP
#define S4R_IO_XML_DOCTYPEDECLARATION_HPP

#include "msvc6.h"
#include "io/TextLineReader.hpp"

namespace io {
namespace xml {

class DocTypeDeclaration {
public:
    /* 0x58B5A0 (thiscall, the owner in ecx, one argument: the reader; ret 4; bool in al) */
    static bool ReadDocTypeDecl(void *owner, TextLineReader *reader);
};

/* the thunk of 0x58B5A0: thiscall (the owner in ecx), one argument (the reader), ret 4; bool in al */
bool CC_THISCALL S4R_DocTypeDeclaration_ReadDocTypeDecl(void *owner, TextLineReader *reader);

} // namespace xml
} // namespace io

#endif
