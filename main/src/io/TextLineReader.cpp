/**
 * @file TextLineReader.cpp
 * @brief TextLineReader (guess: a character reader that folds CR and CRLF into LF)
 * @details
 *   `src/io/TextLineReader.cpp` (with `TextLineReader.hpp`)
 *   the function 0x58AAB0 (thiscall, no arguments, returns the character in al). It has 49 call sites, among them
 *   0x58DC59 in a text parser (not rebuilt). Hooked.
 */

/*
 * Original code (0x58AAB0):
 *   mov edx, [ecx+8]            ; pos
 *   push esi
 *   mov esi, [ecx+0xc]          ; end
 *   cmp edx, esi
 *   jb  have
 *   inc esi                     ; at the end: pos = end + 1
 *   xor al, al
 *   mov [ecx+8], esi
 *   pop esi
 *   ret
 *   have:
 *   mov al, [edx]
 *   inc edx
 *   cmp al, 0xd
 *   mov [ecx+8], edx
 *   jne keep
 *   cmp edx, esi                ; CR: an LF after it is part of the same newline
 *   jae cr_done
 *   cmp byte [edx], 0xa
 *   jne cr_done
 *   inc edx
 *   mov [ecx+8], edx
 *   cr_done:
 *   mov al, 0xa
 *   keep:
 *   mov edx, [ecx+0x14]         ; column
 *   mov [ecx+0x18], edx         ; savedColumn = column
 *   cmp al, 0xa
 *   jne advance
 *   mov edx, [ecx+0x10]         ; line
 *   mov dword [ecx+0x14], 0     ; column = 0
 *   inc edx
 *   pop esi
 *   mov [ecx+0x10], edx         ; line++
 *   ret
 *   advance:
 *   inc edx
 *   pop esi
 *   mov [ecx+0x14], edx         ; column++
 *   ret
 */
#include "io/TextLineReader.hpp"
#include "s4.h"

uint8_t TextLineReader::NextChar()
{
    if (pos >= end) {
        pos = end + 1;
        return 0;
    }

    uint8_t c = *pos;
    ++pos;
    if (c == 0x0D) {
        if (pos < end && *pos == 0x0A) {
            ++pos;
        }
        c = 0x0A;
    }

    savedColumn = column;
    if (c == 0x0A) {
        column = 0;
        ++line;
    } else {
        ++column;
    }
    return c;
}

uint8_t CC_THISCALL S4R_TextLineReader_NextChar(TextLineReader *self)
{
    const uint8_t result = self->NextChar();
    S4R_NO_TAIL_JUMP();
    return result;
}
