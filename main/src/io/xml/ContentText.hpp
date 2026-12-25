/*
 * ContentText: the character loop of the element content (guess; the owner class is not known).
 *
 *   0x58D470 (thiscall, the node in ecx, one argument: the reader; ret 4; no result; guess: ReadContentText):
 *            each character of the loop is dispatched: NUL raises error 1; '&' steps back, then the reference helper
 *            0x58FBA0 (thiscall, the node, the reader mark and 0) and 0x58D710 (thiscall, the node, the reader) run, and the
 *            loop goes on with a new mark; '<' steps back, 0x58FBA0 runs, and 0x58D780 (thiscall, the node, the reader;
 *            bool) ends the loop when it answers true, else the loop goes on with a new mark; ']' is followed by "]>" (the
 *            matched keyword raises error 0x0F); any other character must be a blank (space, tab, LF, CR) or not a control
 *            character, else error 2. The mark is the reader's position, line and column (+0x08, +0x10, +0x14) with the
 *            reader itself in front.
 *
 * Callees by address (not rebuilt here): 0x58FBA0 (thiscall, the node; the mark pointer and 0; ret 8), 0x58D710 (thiscall;
 * the reader; ret 4), 0x58D780 (thiscall; the reader; bool; ret 4).
 */
#ifndef S4R_IO_XML_CONTENTTEXT_HPP
#define S4R_IO_XML_CONTENTTEXT_HPP

#include "msvc6.h"
#include "io/TextLineReader.hpp"

namespace io {
namespace xml {

class ContentText {
public:
    /* 0x58D470 (thiscall, the node in ecx, one argument: the reader; ret 4; no result) */
    static void ReadContentText(void *node, TextLineReader *reader);
};

/* the thunk of 0x58D470: thiscall (the node in ecx), one argument (the reader), ret 4 */
void CC_THISCALL S4R_ContentText_ReadContentText(void *node, TextLineReader *reader);

} // namespace xml
} // namespace io

#endif
