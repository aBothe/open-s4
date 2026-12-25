/**
 * @file NDataDeclaration.cpp
 * @brief NDataDeclaration: the NDATA part of an unparsed entity declaration (see NDataDeclaration.hpp)
 */

#include "io/xml/NDataDeclaration.hpp"
#include "io/xml/NameToken.hpp"
#include "io/xml/ReadNameSlot.hpp"

namespace io {
namespace xml {

/*
 * Original code (0x58C6B0, thiscall, the owner unused, one argument: the reader; ret 4; bool in al):
 *   save pos, line, column
 *   if !SkipBlanks() return false                      (no restore)
 *   if !MatchKeyword("NDATA") { restore pos, line, column; return false }
 *   slot = { flag = low byte of reader }
 *   if !SkipBlanks() or !ReadName(slot) RaiseError(0x27)
 *   return true                                        (slot released)
 */
bool NDataDeclaration::ReadNDataDecl(void *owner, TextLineReader *reader)
{
    (void)owner;
    uint8_t *const savedPos = reader->pos;
    const uint32_t savedLine = reader->line;
    const uint32_t savedColumn = reader->column;

    if (!reader->SkipBlanks()) {
        return false;
    }
    if (!reader->MatchKeyword("NDATA")) {
        reader->pos = savedPos;
        reader->line = savedLine;
        reader->column = savedColumn;
        return false;
    }
    ReadNameSlot slot(ReadNameSlot::FlagFromReader(reader));
    if (!reader->SkipBlanks() || !NameToken::ReadName(reader, &slot)) {
        reader->RaiseError(0x27);
    }
    return true;
}

bool CC_THISCALL S4R_NDataDeclaration_ReadNDataDecl(void *owner, TextLineReader *reader)
{
    const bool result = NDataDeclaration::ReadNDataDecl(owner, reader);
    S4R_NO_TAIL_JUMP();
    return result;
}

} // namespace xml
} // namespace io
