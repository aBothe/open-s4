/*
 * EntityDecl: the <!ENTITY> declaration (guess; the owner class is not known; the definitions are in EntityDeclaration).
 *
 *   0x58C4C0 (thiscall, the owner in ecx, one argument: the reader; ret 4; bool in al; guess: ReadEntityDecl):
 *            false unless "<!ENTITY" matches; then SkipBlanks (error 0x26). A '%' makes a parameter entity: a name, the
 *            parameter entity definition (0x58C780) between blanks; otherwise a name, blanks and the entity definition
 *            (0x58C670). Any failure raises error 0x26. Then SkipBlanks and '>' (error 0x26). Returns true.
 */
#ifndef S4R_IO_XML_ENTITYDECL_HPP
#define S4R_IO_XML_ENTITYDECL_HPP

#include "msvc6.h"
#include "io/TextLineReader.hpp"

namespace io {
namespace xml {

class EntityDecl {
public:
    /* 0x58C4C0 (thiscall, the owner in ecx, one argument: the reader; ret 4; bool in al) */
    static bool ReadEntityDecl(void *owner, TextLineReader *reader);
};

/* the thunk of 0x58C4C0: thiscall (the owner in ecx), one argument (the reader), ret 4; bool in al */
bool CC_THISCALL S4R_EntityDecl_ReadEntityDecl(void *owner, TextLineReader *reader);

} // namespace xml
} // namespace io

#endif
