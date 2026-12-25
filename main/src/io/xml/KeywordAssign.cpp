/**
 * @file KeywordAssign.cpp
 * @brief KeywordAssign: a keyword followed by '=' (guess; see KeywordAssign.hpp)
 * @details
 *   Function 0x58AD30 of S4_Main.exe. Uses the rebuilt TextLineReader members (SkipBlanks, MatchKeyword, ReadEquals, RaiseError).
 */

#include "io/xml/KeywordAssign.hpp"

namespace io {
namespace xml {

/*
 * Original code (0x58AD30, thiscall, one argument: the keyword; ret 4; bool in al):
 *   save pos (edi), line (ebx), column (ebp)
 *   if !SkipBlanks() return false
 *   if MatchKeyword(keyword):
 *       if !ReadEquals() RaiseError(3)
 *       return true
 *   restore pos, line, column
 *   return false
 */
bool KeywordAssign::ReadKeywordAssign(TextLineReader *reader, const char *keyword)
{
    uint8_t *const savedPos = reader->pos;
    const uint32_t savedLine = reader->line;
    const uint32_t savedColumn = reader->column;

    if (!reader->SkipBlanks()) {
        return false;
    }
    if (reader->MatchKeyword(keyword)) {
        if (!reader->ReadEquals()) {
            reader->RaiseError(3);
        }
        return true;
    }
    reader->pos = savedPos;
    reader->line = savedLine;
    reader->column = savedColumn;
    return false;
}

} // namespace xml
} // namespace io

bool CC_THISCALL S4R_KeywordAssign_ReadKeywordAssign(TextLineReader *self, const char *keyword)
{
    const bool result = io::xml::KeywordAssign::ReadKeywordAssign(self, keyword);
    S4R_NO_TAIL_JUMP();
    return result;
}
