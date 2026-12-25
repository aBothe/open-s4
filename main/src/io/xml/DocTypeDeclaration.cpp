/**
 * @file DocTypeDeclaration.cpp
 * @brief DocTypeDeclaration: the <!DOCTYPE> declaration (see DocTypeDeclaration.hpp)
 */

#include "io/xml/DocTypeDeclaration.hpp"
#include "io/xml/ElementContentModel.hpp"
#include "io/xml/NameToken.hpp"
#include "io/xml/ParameterEntityRef.hpp"
#include "io/xml/ReadNameSlot.hpp"

namespace io {
namespace xml {

/*
 * Original code (0x58B5A0, thiscall, the owner in ecx, one argument: the reader; ret 4; bool in al):
 *   if !MatchKeyword("<!DOCTYPE") return false
 *   if !SkipBlanks() RaiseError(0x1A)
 *   slot = { flag = low byte of reader }; if !ReadName(slot) RaiseError(0x1A)
 *   SkipBlanks()                                                  (result not tested)
 *   if ReadExternalId(reader) SkipBlanks()                        (0x58CA00; result of SkipBlanks not tested)
 *   if NextCharIs('[') {
 *       if !NextCharIs(']') {
 *           do {
 *               if !SkipBlanks() and !ReadMarkupDecl(owner, reader) and !ReadParameterEntityRef(owner, reader) RaiseError(0x1A)
 *           } while !NextCharIs(']')
 *       }
 *       SkipBlanks()
 *   }
 *   if !NextCharIs('>') RaiseError(0x1A)
 *   return true                                                   (slot released)
 */
bool DocTypeDeclaration::ReadDocTypeDecl(void *owner, TextLineReader *reader)
{
    if (!reader->MatchKeyword("<!DOCTYPE")) {
        return false;
    }
    if (!reader->SkipBlanks()) {
        reader->RaiseError(0x1A);
    }
    ReadNameSlot slot(ReadNameSlot::FlagFromReader(reader));
    if (!NameToken::ReadName(reader, &slot)) {
        reader->RaiseError(0x1A);
    }
    reader->SkipBlanks();
    if (TextLineReader::ReadExternalId(reader)) {
        reader->SkipBlanks();
    }
    if (reader->NextCharIs('[')) {
        if (!reader->NextCharIs(']')) {
            do {
                if (!reader->SkipBlanks()) {
                    if (!ElementContentModel::ReadMarkupDecl(owner, reader)
                        && !ParameterEntityRef::ReadParameterEntityRef(owner, reader)) {
                        reader->RaiseError(0x1A);
                    }
                }
            } while (!reader->NextCharIs(']'));
        }
        reader->SkipBlanks();
    }
    if (!reader->NextCharIs('>')) {
        reader->RaiseError(0x1A);
    }
    return true;
}

bool CC_THISCALL S4R_DocTypeDeclaration_ReadDocTypeDecl(void *owner, TextLineReader *reader)
{
    const bool result = DocTypeDeclaration::ReadDocTypeDecl(owner, reader);
    S4R_NO_TAIL_JUMP();
    return result;
}

} // namespace xml
} // namespace io
