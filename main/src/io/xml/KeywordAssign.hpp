/*
 * KeywordAssign: a keyword followed by '=' in an XML declaration (guess: ReadKeywordAssign).
 *
 *   0x58AD30 (thiscall, the reader in ecx, one argument: the keyword; ret 4; bool in al): the position, line and column are
 *            saved; SkipBlanks, then a failed SkipBlanks returns false. MatchKeyword(keyword) then reads the keyword; when it
 *            matches, ReadEquals must follow, else error 3 (RaiseError). Returns true. When the keyword does not match, the
 *            saved pos, line and column are restored and false is returned.
 */
#ifndef S4R_IO_XML_KEYWORDASSIGN_HPP
#define S4R_IO_XML_KEYWORDASSIGN_HPP

#include "msvc6.h"
#include "io/TextLineReader.hpp"

namespace io {
namespace xml {

class KeywordAssign {
public:
    /* 0x58AD30 (thiscall, the reader in ecx, one argument: the keyword; ret 4; bool in al; guess: ReadKeywordAssign) */
    static bool ReadKeywordAssign(TextLineReader *reader, const char *keyword);
};

} // namespace xml
} // namespace io

/* the thunk of 0x58AD30: thiscall (the reader in ecx), one argument (the keyword), ret 4; bool in al */
bool CC_THISCALL S4R_KeywordAssign_ReadKeywordAssign(TextLineReader *self, const char *keyword);

#endif
