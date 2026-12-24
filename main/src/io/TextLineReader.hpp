/*
 * A character reader over a text buffer that folds CR and CRLF into LF and counts lines and columns.
 *
 * Fields used by the original 0x58AAB0 (the size of the whole object is not known):
 *   +0x08: pos, the read position in the buffer
 *   +0x0C: end, the end of the buffer
 *   +0x10: line, the current line number
 *   +0x14: column, the current column
 *   +0x18: savedColumn, the column before the last character was read
 *
 * Guess: the owner class is not known yet, so this is the reader's own name.
 */
#ifndef S4R_IO_TEXTLINEREADER_HPP
#define S4R_IO_TEXTLINEREADER_HPP

#include "msvc6.h"

struct TextLineReader {
    uint32_t unknown00[2]; /* +0x00 to +0x07: not used by 0x58AAB0 */
    uint8_t *pos;          /* +0x08 */
    uint8_t *end;          /* +0x0C */
    uint32_t line;         /* +0x10 */
    uint32_t column;       /* +0x14 */
    uint32_t savedColumn;  /* +0x18 */

    /* 0x58AAB0 (thiscall, no arguments; returns the character in al):
     * at the end of the buffer the position moves one past the end and the result is 0;
     * a CR, or a CR followed by LF, reads as LF; a LF starts a new line, any other character advances the column. */
    uint8_t NextChar();

    /* 0x58B880 (cdecl, one argument: the character; ret, bool in al; guess: a token character test):
     * a letter or a digit is a symbol character; any other character is one of the 23 bytes at 0x604CBC..0x604CD2 */
    static bool IsSymbolChar(uint8_t c);

    /* 0x58B7B0 (stdcall, one argument: the reader; ret 4; guess: skips a quoted text):
     * the first character must be a quote (' or "); the text runs to the same quote. A zero character (end of buffer) raises
     * error 1; a control character other than tab, LF or CR (a signed byte below 0x20, so 0x80 and up count) raises error 2
     * (both through 0x58AA20). Returns false when there is no opening quote. */
    static bool ReadQuoted(TextLineReader *self);

    /* 0x58B810 (stdcall, one argument: the reader; ret 4; guess: reads a quoted symbol):
     * like ReadQuoted, but every character inside the quotes must be a symbol character (IsSymbolChar), else error 0x1C
     * (through 0x58AA20). Returns false when there is no opening quote. */
    static bool ReadQuotedSymbols(TextLineReader *self);
};

static_assert(offsetof(TextLineReader, pos) == 0x08, "pos");
static_assert(offsetof(TextLineReader, end) == 0x0C, "end");
static_assert(offsetof(TextLineReader, line) == 0x10, "line");
static_assert(offsetof(TextLineReader, column) == 0x14, "column");
static_assert(offsetof(TextLineReader, savedColumn) == 0x18, "savedColumn");

/* the thunk of 0x58AAB0: the character comes back in al */
uint8_t CC_THISCALL S4R_TextLineReader_NextChar(TextLineReader *self);

/* the thunk of 0x58B880: cdecl, the result is bool in al */
bool CC_CDECL S4R_TextLineReader_IsSymbolChar(uint8_t c);

/* the thunk of 0x58B7B0: stdcall, one argument (the reader), ret 4 */
bool CC_STDCALL S4R_TextLineReader_ReadQuoted(TextLineReader *self);

/* the thunk of 0x58B810: stdcall, one argument (the reader), ret 4 */
bool CC_STDCALL S4R_TextLineReader_ReadQuotedSymbols(TextLineReader *self);

#endif
