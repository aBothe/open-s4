/* io/xml/EntityDeclaration.hpp - the definitions of an <!ENTITY> declaration (guess: the class is the DTD's markup
 * declaration reader; its name is a guess from the entity definitions it reads, and the owner in ecx is not used).
 *
 * Functions (in the original's address order):
 *   0x58C670 ReadEntityDef (thiscall, one argument: the reader; ret 4; bool in al): an entity value (0x58C7B0), or an
 *            external id (0x58CA00) followed by an optional NDATA declaration (0x58C6B0, not rebuilt).
 *   0x58C780 ReadParameterEntityDef (thiscall, one argument: the reader; ret 4; bool in al): an entity value (0x58C7B0), or
 *            an external id (0x58CA00); no NDATA.
 *
 * Not rebuilt yet (called by their address from here): 0x58C7B0 (the quoted entity value with parameter-entity references,
 * thiscall with the owner, one argument; it has an SEH frame and calls 0x58DB90 and 0x58B6F0 that are not rebuilt) and 0x58C6B0 (the NDATA
 * declaration, ret 4; SEH frame; its std::string local is built with a byte copied from the argument,
 * which is the empty allocator of the string and is not read).
 */
#ifndef S4R_IO_XML_ENTITYDECLARATION_HPP
#define S4R_IO_XML_ENTITYDECLARATION_HPP

#include "msvc6.h"
#include "io/TextLineReader.hpp"

namespace io {
namespace xml {

class EntityDeclaration {
public:
    /* 0x58C670 (thiscall, the owner in ecx, one argument: the reader; ret 4; bool in al; guess: ReadEntityDef).
     * The owner is passed on to the NDATA declaration (0x58C6B0), which does not read it either. */
    static bool ReadEntityDef(void *owner, TextLineReader *reader);

    /* 0x58C780 (thiscall, the owner in ecx, one argument: the reader; ret 4; bool in al; guess: ReadParameterEntityDef).
     * The owner is passed on to the entity value (0x58C7B0) and to the external id (0x58CA00). */
    static bool ReadParameterEntityDef(void *owner, TextLineReader *reader);
};

/* thunks: thiscall (the owner in ecx), one argument (the reader), ret 4; bool in al */
bool CC_THISCALL S4R_EntityDeclaration_ReadEntityDef(void *owner, TextLineReader *reader);
bool CC_THISCALL S4R_EntityDeclaration_ReadParameterEntityDef(void *owner, TextLineReader *reader);

} // namespace xml
} // namespace io

#endif
