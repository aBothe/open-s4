/**
 * @file EntityDecl.cpp
 * @brief EntityDecl: the <!ENTITY> declaration (see EntityDecl.hpp)
 */

#include "io/xml/EntityDecl.hpp"
#include "io/xml/EntityDeclaration.hpp"
#include "io/xml/NameToken.hpp"
#include "io/xml/ReadNameSlot.hpp"

namespace io {
namespace xml {

/*
 * Original code (0x58C4C0, thiscall, the owner in ecx, one argument: the reader; ret 4; bool in al):
 *   if !MatchKeyword("<!ENTITY") return false
 *   if !SkipBlanks() RaiseError(0x26)
 *   if NextCharIs('%') {
 *       slot = { flag = low byte of reader }
 *       if !SkipBlanks() or !ReadName(slot) or !SkipBlanks() or !ReadParameterEntityDef(owner, reader) RaiseError(0x26)
 *   } else {
 *       slot = { flag = low byte of reader }
 *       if !ReadName(slot) or !SkipBlanks() or !ReadEntityDef(owner, reader) RaiseError(0x26)
 *   }                                                      (slot released)
 *   SkipBlanks()                                           (result not tested)
 *   if !NextCharIs('>') RaiseError(0x26)
 *   return true
 */
bool EntityDecl::ReadEntityDecl(void *owner, TextLineReader *reader)
{
    if (!reader->MatchKeyword("<!ENTITY")) {
        return false;
    }
    if (!reader->SkipBlanks()) {
        reader->RaiseError(0x26);
    }
    if (reader->NextCharIs('%')) {
        ReadNameSlot slot(ReadNameSlot::FlagFromReader(reader));
        if (!reader->SkipBlanks() || !NameToken::ReadName(reader, &slot) || !reader->SkipBlanks()
            || !EntityDeclaration::ReadParameterEntityDef(owner, reader)) {
            reader->RaiseError(0x26);
        }
    } else {
        ReadNameSlot slot(ReadNameSlot::FlagFromReader(reader));
        if (!NameToken::ReadName(reader, &slot) || !reader->SkipBlanks()
            || !EntityDeclaration::ReadEntityDef(owner, reader)) {
            reader->RaiseError(0x26);
        }
    }
    reader->SkipBlanks();
    if (!reader->NextCharIs('>')) {
        reader->RaiseError(0x26);
    }
    return true;
}

bool CC_THISCALL S4R_EntityDecl_ReadEntityDecl(void *owner, TextLineReader *reader)
{
    const bool result = EntityDecl::ReadEntityDecl(owner, reader);
    S4R_NO_TAIL_JUMP();
    return result;
}

} // namespace xml
} // namespace io
