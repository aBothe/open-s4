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
};

static_assert(offsetof(TextLineReader, pos) == 0x08, "pos");
static_assert(offsetof(TextLineReader, end) == 0x0C, "end");
static_assert(offsetof(TextLineReader, line) == 0x10, "line");
static_assert(offsetof(TextLineReader, column) == 0x14, "column");
static_assert(offsetof(TextLineReader, savedColumn) == 0x18, "savedColumn");

/* the thunk of 0x58AAB0: the character comes back in al */
uint8_t CC_THISCALL S4R_TextLineReader_NextChar(TextLineReader *self);

#endif
