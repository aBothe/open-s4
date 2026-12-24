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
    uint32_t unknown00;    /* +0x00: not used by 0x58AAB0 */
    uint8_t *start;        /* +0x04: the start of the buffer (guess; set by Init, the lower bound of 0x58AB00) */
    uint8_t *pos;          /* +0x08 */
    uint8_t *end;          /* +0x0C */
    uint32_t line;         /* +0x10 */
    uint32_t column;       /* +0x14 */
    uint32_t savedColumn;  /* +0x18 */

    /* 0x58AAB0 (thiscall, no arguments; returns the character in al):
     * at the end of the buffer the position moves one past the end and the result is 0;
     * a CR, or a CR followed by LF, reads as LF; a LF starts a new line, any other character advances the column. */
    uint8_t NextChar();

    /* 0x58AB00 (thiscall, no arguments; plain ret): steps back one character (guess: UnreadChar). The eax left by the
     * original at its ret is not reproduced (void); no caller reads it. */
    void StepBack();

    /* 0x58AB50 (thiscall, one argument: the keyword; ret 4; bool in al): the keyword's characters are read with NextChar and
     * compared one by one. A mismatch restores pos, line and column and returns false; the end of the keyword returns true. */
    bool MatchKeyword(const char *keyword);

    /* 0x58AD00 (thiscall, one argument: the expected character; ret 4; guess: NextCharIs):
     * reads the next character; if it is the expected one returns true, else steps back (0x58AB00) and returns false */
    bool NextCharIs(uint8_t expected);

    /* 0x58AFD0 (thiscall, two arguments: start, length; ret 8; guess: Init):
     * start = pos = buffer start, end = start + length, line = 1, column = 1; then calls BuildFromReader (0x58B000) and returns
     * the value that call leaves in eax */
    uint32_t Init(uint8_t *bufferStart, uint32_t length);

    /* 0x58B000 (cdecl, one argument: the reader; plain ret; the result in eax): a 0x58 byte object is allocated (operator new
     * 0x5B0242) and constructed (0x593850, whose eax is the object used from here on; null when the allocation gave null, and the
     * calls below then run with a null object, as the original does). Then 0x58B120 and 0x58B0A0 (thiscall, the reader; not rebuilt),
     * ReadRepeated (0x58B560) with the object as owner, and a NextChar (0x58AAB0): a non-zero character raises error 0x2B (0x58AA20).
     * Returns the object. The original's SEH frame only destroys the object on unwinding: it is not reproduced. Static; the
     * class that owns the object is not known (a guess: the reader's own function). */
    static void *BuildFromReader(TextLineReader *reader);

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

    /* 0x58AC20 (thiscall, one argument: the output dword; ret 4; guess: ReadDecimal):
     * the next character must be a decimal digit, else false (the character is kept). The digits are read into *out as 10 * value + digit
     * until a non-digit, which is stepped back (0x58AB00); returns true. */
    bool ReadDecimal(uint32_t *out);

    /* 0x58AC70 (thiscall, one argument: the output dword; ret 4; guess: ReadHex):
     * the next character must be a hex digit (0-9, a-f, A-F), else false. The digits are read into *out as 16 * value + digit
     * until a non-hex character, which is stepped back (0x58AB00); returns true. */
    bool ReadHex(uint32_t *out);

    /* 0x58AD90 (thiscall, no arguments; plain ret; bool in al; guess: SkipBlanks): the next character must be a blank (space,
     * tab, CR or LF), else it is stepped back and false is returned. Blanks are read up to the first other character, which
     * is stepped back; returns true. */
    bool SkipBlanks();

    /* 0x58ADE0 (thiscall, no arguments; plain ret; bool in al; guess: ReadEquals): the state (pos, line, column) is saved;
     * SkipBlanks, then NextCharIs('='), then SkipBlanks, and true. Else the state is restored and false is returned. */
    bool ReadEquals();

    /* 0x58CA00 (thiscall, one argument: the reader; ret 4; bool in al; guess: ReadExternalId): the owner in ecx is not used.
     * SYSTEM, SkipBlanks, a quoted text (ReadQuoted); or PUBLIC, SkipBlanks, a quoted symbol (ReadQuotedSymbols), SkipBlanks,
     * a quoted text (ReadQuoted). Any other step failing raises error 0x29 (through 0x58AA20). Returns false when neither keyword
     * matches (the keyword match is 0x58AB50, not rebuilt). */
    static bool ReadExternalId(TextLineReader *self);

    /* 0x58CAA0 (thiscall, one argument: the reader; ret 4; bool in al; guess: ReadPublicId): the owner in ecx is not used.
     * PUBLIC, then SkipBlanks and a quoted symbol (ReadQuotedSymbols); a failed step raises error 0x2A (through 0x58AA20).
     * Returns false when PUBLIC does not match. */
    static bool ReadPublicId(TextLineReader *self);

    /* 0x58AA20 (thiscall, one argument: the error code; ret 4; never returns): the parse error object is built on the stack
     * (16 bytes: the vptr 0x604CD8, the code, this->line and this->column, the base constructor 0x594060 is not needed as its
     * vptr store is overwritten) and thrown with _CxxThrowException (0x5B0280, info 0x61CB30). */
    void RaiseError(int code);
};

static_assert(offsetof(TextLineReader, start) == 0x04, "start");
static_assert(offsetof(TextLineReader, pos) == 0x08, "pos");
static_assert(offsetof(TextLineReader, end) == 0x0C, "end");
static_assert(offsetof(TextLineReader, line) == 0x10, "line");
static_assert(offsetof(TextLineReader, column) == 0x14, "column");
static_assert(offsetof(TextLineReader, savedColumn) == 0x18, "savedColumn");

/* the thunk of 0x58AA20 (RaiseError): thiscall, one argument (the error code), ret 4; never returns */
void CC_THISCALL S4R_TextLineReader_RaiseError(TextLineReader *self, int code);

/* the thunk of 0x58AAB0: the character comes back in al */
uint8_t CC_THISCALL S4R_TextLineReader_NextChar(TextLineReader *self);

/* the thunk of 0x58AB00 (StepBack): thiscall, no arguments, plain ret */
void CC_THISCALL S4R_TextLineReader_StepBack(TextLineReader *self);

/* the thunk of 0x58AB50 (MatchKeyword): thiscall, one argument (the keyword), ret 4; bool in al */
bool CC_THISCALL S4R_TextLineReader_MatchKeyword(TextLineReader *self, const char *keyword);

/* the thunk of 0x58AD00: thiscall, one argument (the expected character), ret 4; bool in al */
bool CC_THISCALL S4R_TextLineReader_NextCharIs(TextLineReader *self, uint8_t expected);

/* the thunk of 0x58AFD0: thiscall, two arguments (start, length), ret 8; the value of eax is returned */
uint32_t CC_THISCALL S4R_TextLineReader_Init(TextLineReader *self, uint8_t *bufferStart, uint32_t length);

/* the thunk of 0x58B000 (BuildFromReader): cdecl, one argument (the reader), plain ret; the object's address is returned in eax */
uint32_t CC_CDECL S4R_TextLineReader_BuildFromReader(TextLineReader *reader);

/* the thunk of 0x58B880: cdecl, the result is bool in al */
bool CC_CDECL S4R_TextLineReader_IsSymbolChar(uint8_t c);

/* the thunk of 0x58B7B0: stdcall, one argument (the reader), ret 4 */
bool CC_STDCALL S4R_TextLineReader_ReadQuoted(TextLineReader *self);

/* the thunk of 0x58B810: stdcall, one argument (the reader), ret 4 */
bool CC_STDCALL S4R_TextLineReader_ReadQuotedSymbols(TextLineReader *self);

/* the thunk of 0x58AC20: thiscall, one argument (the output dword), ret 4; bool in al */
bool CC_THISCALL S4R_TextLineReader_ReadDecimal(TextLineReader *self, uint32_t *out);

/* the thunk of 0x58AC70: thiscall, one argument (the output dword), ret 4; bool in al */
bool CC_THISCALL S4R_TextLineReader_ReadHex(TextLineReader *self, uint32_t *out);

/* the thunks of 0x58AD90 (SkipBlanks) and 0x58ADE0 (ReadEquals): thiscall, no arguments, plain ret; bool in al */
bool CC_THISCALL S4R_TextLineReader_SkipBlanks(TextLineReader *self);
bool CC_THISCALL S4R_TextLineReader_ReadEquals(TextLineReader *self);

/* the thunks of 0x58CA00 (ReadExternalId) and 0x58CAA0 (ReadPublicId): thiscall, one argument (the reader), ret 4; bool in al.
 * The owner (ecx) is not used by the original and is ignored here. */
bool CC_THISCALL S4R_TextLineReader_ReadExternalId(void *owner, TextLineReader *self);
bool CC_THISCALL S4R_TextLineReader_ReadPublicId(void *owner, TextLineReader *self);

/* the thunk of 0x58B400 (guess: ReadStandalone): stdcall, two arguments (the reader, the output byte), ret 8; eax is 1 on success
 * (the raw eax of the keyword test when the keyword is missing) */
uint32_t CC_STDCALL S4R_TextLineReader_ReadStandalone(TextLineReader *self, uint8_t *out);

/* the thunk of 0x58B560 (guess: ReadRepeated): thiscall, one argument (the reader), ret 4; the owner (ecx) is passed on */
uint32_t CC_THISCALL S4R_TextLineReader_ReadRepeated(void *owner, TextLineReader *self);

#endif
