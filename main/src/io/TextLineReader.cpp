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

/*
 * Original code (0x58AB00, thiscall, no arguments; plain ret):
 *   eax = pos; edx = end; if eax > edx (unsigned) return
 *   edx = start; if pos - 1 < start (unsigned): pos = start; savedColumn = column = line = 1; return
 *   pos = pos - 1; if the byte at pos is LF: when pos > start and the byte before it is CR, pos steps back once more;
 *       line--
 *   column = savedColumn
 */
void TextLineReader::StepBack()
{
    uint8_t *cur = pos;
    if (cur > end)
        return;
    if (reinterpret_cast<uintptr_t>(cur) - 1u < reinterpret_cast<uintptr_t>(start)) {
        pos = start;
        savedColumn = 1;
        column = 1;
        line = 1;
        return;
    }
    --cur;
    pos = cur;
    if (*cur == 0x0A) {
        if (cur > start && cur[-1] == 0x0D) {
            --cur;
            pos = cur;
        }
        --line;
    }
    column = savedColumn;
}

void CC_THISCALL S4R_TextLineReader_StepBack(TextLineReader *self)
{
    self->StepBack();
    S4R_NO_TAIL_JUMP();
}

/*
 * Original code (0x58AB50, thiscall, one argument: the keyword; ret 4; bool in al):
 *   saves pos, line and column; each keyword character is read with NextChar (0x58AAB0) and must equal the next character.
 *   A mismatch restores pos, line and column and returns false; the end of the keyword returns true. savedColumn is not
 *   restored (as in the original).
 */
bool TextLineReader::MatchKeyword(const char *keyword)
{
    uint8_t *const savedPos = pos;
    const uint32_t savedLine = line;
    const uint32_t savedColumnValue = column;
    for (const char *k = keyword; *k != 0; ++k) {
        if (NextChar() != static_cast<uint8_t>(*k)) {
            pos = savedPos;
            line = savedLine;
            column = savedColumnValue;
            return false;
        }
    }
    return true;
}

bool CC_THISCALL S4R_TextLineReader_MatchKeyword(TextLineReader *self, const char *keyword)
{
    const bool result = self->MatchKeyword(keyword);
    S4R_NO_TAIL_JUMP();
    return result;
}

/*
 * Original code (0x58AD00, thiscall, one argument (a byte); ret 4):
 *   push esi; mov esi, ecx
 *   call 0x58AAB0                ; NextChar
 *   cmp al, [esp+8]              ; the expected character
 *   je  match
 *   mov ecx, esi
 *   call 0x58AB00                ; step back one character
 *   xor al, al
 *   pop esi; ret 4
 *   match: mov al, 1; pop esi; ret 4
 */
bool TextLineReader::NextCharIs(uint8_t expected)
{
    if (NextChar() == expected) {
        return true;
    }
    StepBack();
    return false;
}

/*
 * Original code (0x58AFD0, thiscall, two arguments; ret 8):
 *   mov eax, [esp+4]             ; start
 *   mov edx, [esp+8]             ; length
 *   mov [ecx+4], eax; mov [ecx+8], eax
 *   add eax, edx; mov [ecx+0xc], eax
 *   push ecx; mov eax, 1
 *   mov [ecx+0x10], eax; mov [ecx+0x14], eax
 *   call 0x58B000                ; cdecl, one argument (the reader)
 *   add esp, 4; ret 8            ; eax is the result of the call
 */
uint32_t TextLineReader::Init(uint8_t *bufferStart, uint32_t length)
{
    start = bufferStart;
    pos = bufferStart;
    end = bufferStart + length;
    line = 1;
    column = 1;
    return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(BuildFromReader(this)));
}

uint32_t CC_THISCALL S4R_TextLineReader_Init(TextLineReader *self, uint8_t *bufferStart, uint32_t length)
{
    const uint32_t result = self->Init(bufferStart, length);
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_CDECL S4R_TextLineReader_BuildFromReader(TextLineReader *reader)
{
    const uint32_t result = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(TextLineReader::BuildFromReader(reader)));
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_TextLineReader_NextCharIs(TextLineReader *self, uint8_t expected)
{
    const bool result = self->NextCharIs(expected);
    S4R_NO_TAIL_JUMP();
    return result;
}

/*
 * Original code (0x58B880, cdecl, one argument; bool in al):
 *   letters 'a'..'z' and 'A'..'Z' and digits '0'..'9' return 1 (the signed compares give the same result for bytes 0x80 and up,
 *   which go to the table); any other byte is searched in the 23 bytes from 0x604CBC to 0x604CD3 (exclusive).
 */
bool TextLineReader::IsSymbolChar(uint8_t c)
{
    if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) {
        return true;
    }
    const uint8_t *table = (const uint8_t *)0x00604CBCu;
    const uint8_t *tableEnd = (const uint8_t *)0x00604CD3u;
    for (; table < tableEnd; ++table) {
        if (*table == c) {
            return true;
        }
    }
    return false;
}

/* 0x58AA20 (thiscall, one argument: the code; ret 4; never returns): the parse error object of the original is 16 bytes at
 * the bottom of the frame: vptr 0x604CD8 (stored last by its constructor 0x58DFA0, after the base's 0x604CDC), the code, this->line
 * (+0x10) and this->column (+0x14). It is thrown with _CxxThrowException (0x5B0280, stdcall) and the throw info 0x61CB30. */
void TextLineReader::RaiseError(int code)
{
    struct ParseError {
        uint32_t vptr;      /* +0x00: 0x604CD8 */
        uint32_t code;      /* +0x04 */
        uint32_t line;      /* +0x08: the reader's line */
        uint32_t column;    /* +0x0C: the reader's column */
    };
    ParseError error;
    error.vptr = 0x00604CD8u;
    error.code = static_cast<uint32_t>(code);
    error.line = this->line;
    error.column = this->column;
    ((void(CC_STDCALL *)(void *, const void *))0x005B0280u)(&error, reinterpret_cast<const void *>(0x0061CB30u));
}

/* the thunk of 0x58AA20: the original calling convention (thiscall, one argument, ret 4) */
void CC_THISCALL S4R_TextLineReader_RaiseError(TextLineReader *self, int code)
{
    self->RaiseError(code);
    __builtin_trap();   /* never reached: as in the original, the call does not return and there is no ret */
}

/*
 * Original code (0x58B000, cdecl, one argument: the reader; plain ret; eax is the object):
 *   push 0x58; call 0x5B0242              ; operator new of 0x58 bytes (cdecl)
 *   test eax, eax; je null                ; the object: esi = 0 when the allocation gave null
 *   mov ecx, eax; call 0x593850           ; constructor, thiscall; esi = its eax
 *   push reader; ecx = esi; call 0x58B120 ; thiscall, ret 4
 *   push reader; ecx = esi; call 0x58B0A0 ; thiscall, ret 4
 *   push reader; ecx = esi; call 0x58B560 ; ReadRepeated (rebuilt; the owner is ecx)
 *   ecx = reader; call 0x58AAB0           ; NextChar: al is the character
 *   test al, al; je done
 *   push 0x2B; ecx = reader; call 0x58AA20 ; raise error 0x2B
 *   done: mov eax, esi; ... ret
 * The SEH frame (-1 .. 1 states) only destroys the object while an exception unwinds; the normal path has no such call.
 */
void *TextLineReader::BuildFromReader(TextLineReader *reader)
{
    using Ctor = void *(CC_THISCALL *)(void *);
    using Step = void (CC_THISCALL *)(void *, TextLineReader *);

    void *obj = ((void *(CC_CDECL *)(uint32_t))0x005B0242u)(0x58u);
    void *esi = nullptr;
    if (obj != nullptr)
        esi = reinterpret_cast<Ctor>(0x00593850u)(obj);

    reinterpret_cast<Step>(0x0058B120u)(esi, reader);
    reinterpret_cast<Step>(0x0058B0A0u)(esi, reader);
    S4R_TextLineReader_ReadRepeated(esi, reader);

    if (reader->NextChar() != 0)
        reader->RaiseError(0x2B);
    return esi;
}

/*
 * Original code (0x58B7B0, stdcall, ret 4; the reader is the argument, ecx is not used):
 *   quote = NextChar(); if quote is not ' or " return false
 *   loop: c = NextChar(); if c == quote return true
 *         if c == 0 raise 1
 *         if c != 9, 0x0A, 0x0D and (signed) c < 0x20 raise 2
 *         back to loop
 */
bool TextLineReader::ReadQuoted(TextLineReader *self)
{
    const uint8_t quote = self->NextChar();
    if (quote != '\'' && quote != '"') {
        return false;
    }
    for (;;) {
        const uint8_t c = self->NextChar();
        if (c == quote) {
            return true;
        }
        if (c == 0) {
            self->RaiseError(1);
        } else if (c != 0x09 && c != 0x0A && c != 0x0D && static_cast<int8_t>(c) < 0x20) {
            self->RaiseError(2);
        }
    }
}

/*
 * Original code (0x58B810, stdcall, ret 4; the reader is the argument):
 *   quote = NextChar(); if quote is not ' or " return false
 *   loop: c = NextChar(); if c == quote return true
 *         if c == 0 raise 1
 *         if !IsSymbolChar(c) raise 0x1C
 *         back to loop
 */
bool TextLineReader::ReadQuotedSymbols(TextLineReader *self)
{
    const uint8_t quote = self->NextChar();
    if (quote != '\'' && quote != '"') {
        return false;
    }
    for (;;) {
        const uint8_t c = self->NextChar();
        if (c == quote) {
            return true;
        }
        if (c == 0) {
            self->RaiseError(1);
        } else if (!IsSymbolChar(c)) {
            self->RaiseError(0x1C);
        }
    }
}

/*
 * Original code (0x58CA00, thiscall, one argument: the reader; ret 4; the owner in ecx is not used):
 *   if MatchKeyword("SYSTEM"):
 *       if !SkipBlanks or !ReadQuoted: raise 0x29
 *       return true
 *   if !MatchKeyword("PUBLIC") return false
 *   if !SkipBlanks or !ReadQuotedSymbols or !SkipBlanks or !ReadQuoted: raise 0x29
 *   return true
 */
bool TextLineReader::ReadExternalId(TextLineReader *self)
{
    if (self->MatchKeyword("SYSTEM")) {
        if (!self->SkipBlanks() || !ReadQuoted(self)) {
            self->RaiseError(0x29);
        }
        return true;
    }
    if (!self->MatchKeyword("PUBLIC")) {
        return false;
    }
    if (!self->SkipBlanks() || !ReadQuotedSymbols(self) || !self->SkipBlanks() || !ReadQuoted(self)) {
        self->RaiseError(0x29);
    }
    return true;
}

/*
 * Original code (0x58CAA0, thiscall, one argument: the reader; ret 4; the owner in ecx is not used):
 *   if !MatchKeyword("PUBLIC") return false
 *   if !SkipBlanks or !ReadQuotedSymbols: raise 0x2A
 *   return true
 */
bool TextLineReader::ReadPublicId(TextLineReader *self)
{
    if (!self->MatchKeyword("PUBLIC")) {
        return false;
    }
    if (!self->SkipBlanks() || !ReadQuotedSymbols(self)) {
        self->RaiseError(0x2A);
    }
    return true;
}

bool CC_CDECL S4R_TextLineReader_IsSymbolChar(uint8_t c)
{
    const bool result = TextLineReader::IsSymbolChar(c);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_STDCALL S4R_TextLineReader_ReadQuoted(TextLineReader *self)
{
    const bool result = TextLineReader::ReadQuoted(self);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_STDCALL S4R_TextLineReader_ReadQuotedSymbols(TextLineReader *self)
{
    const bool result = TextLineReader::ReadQuotedSymbols(self);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_TextLineReader_ReadExternalId(void *owner, TextLineReader *self)
{
    (void)owner;
    const bool result = TextLineReader::ReadExternalId(self);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_TextLineReader_ReadPublicId(void *owner, TextLineReader *self)
{
    (void)owner;
    const bool result = TextLineReader::ReadPublicId(self);
    S4R_NO_TAIL_JUMP();
    return result;
}

/*
 * Original code (0x58AC20, thiscall, one argument (the output dword); ret 4):
 *   c = NextChar(); if c < '0' or c > '9' (signed bytes) return false
 *   *out = 0
 *   loop: if c is a digit: *out = 10 * *out + (c - '0'); c = NextChar(); repeat
 *   step back (0x58AB00); return true
 */
bool TextLineReader::ReadDecimal(uint32_t *out)
{
    uint8_t c = NextChar();
    const int8_t first = static_cast<int8_t>(c);
    if (first < '0' || first > '9') {
        return false;
    }
    *out = 0;
    for (;;) {
        const int8_t s = static_cast<int8_t>(c);
        if (s < '0' || s > '9') {
            break;
        }
        *out = *out * 10u + static_cast<uint32_t>(static_cast<int32_t>(s) - '0');
        c = NextChar();
    }
    StepBack();
    return true;
}

/*
 * Original code (0x58AC70, thiscall, one argument (the output dword); ret 4):
 *   c = NextChar(); if c is not a hex digit (0-9, a-f, A-F; signed compares) return false
 *   *out = 0
 *   loop: digit value v (0-9: c - '0'; a-f: c - 0x57; A-F: c - 0x37): *out = 16 * *out + v; c = NextChar(); repeat while c is hex
 *   step back (0x58AB00); return true
 */
bool TextLineReader::ReadHex(uint32_t *out)
{
    uint8_t c = NextChar();
    const int8_t first = static_cast<int8_t>(c);
    const bool firstHex = (first >= '0' && first <= '9') || (first >= 'a' && first <= 'f') || (first >= 'A' && first <= 'F');
    if (!firstHex) {
        return false;
    }
    *out = 0;
    for (;;) {
        const int32_t s = static_cast<int8_t>(c);
        uint32_t value = 0;
        if (s >= '0' && s <= '9') {
            value = static_cast<uint32_t>(s - 0x30);
        } else if (s >= 'a' && s <= 'f') {
            value = static_cast<uint32_t>(s - 0x57);
        } else if (s >= 'A' && s <= 'F') {
            value = static_cast<uint32_t>(s - 0x37);
        } else {
            break;
        }
        *out = (*out << 4) + value;
        c = NextChar();
    }
    StepBack();
    return true;
}

bool CC_THISCALL S4R_TextLineReader_ReadDecimal(TextLineReader *self, uint32_t *out)
{
    const bool result = self->ReadDecimal(out);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_TextLineReader_ReadHex(TextLineReader *self, uint32_t *out)
{
    const bool result = self->ReadHex(out);
    S4R_NO_TAIL_JUMP();
    return result;
}

/*
 * Original code (0x58AD90, thiscall, no arguments; plain ret):
 *   c = NextChar(); if c is not one of 0x20, 9, 0xD, 0xA: step back (0x58AB00); return false
 *   loop: c = NextChar(); repeat while c is one of those blanks
 *   step back (0x58AB00); return true
 */
bool TextLineReader::SkipBlanks()
{
    const auto isBlank = [](uint8_t c) { return c == 0x20 || c == 0x09 || c == 0x0D || c == 0x0A; };
    uint8_t c = NextChar();
    if (!isBlank(c)) {
        StepBack();
        return false;
    }
    do {
        c = NextChar();
    } while (isBlank(c));
    StepBack();
    return true;
}

/*
 * Original code (0x58ADE0, thiscall, no arguments; plain ret): the position, the line and the column are saved (+8, +0x10,
 * +0x14); SkipBlanks; if NextCharIs('=') (0x3D): SkipBlanks, return true. Else the three values are restored and the result
 * is false (the al of NextCharIs).
 */
bool TextLineReader::ReadEquals()
{
    uint8_t *const savedPos = pos;
    const uint32_t savedLine = line;
    const uint32_t savedColumnValue = column;
    SkipBlanks();
    if (NextCharIs(0x3D)) {
        SkipBlanks();
        return true;
    }
    pos = savedPos;
    line = savedLine;
    column = savedColumnValue;
    return false;
}

bool CC_THISCALL S4R_TextLineReader_SkipBlanks(TextLineReader *self)
{
    const bool result = self->SkipBlanks();
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_TextLineReader_ReadEquals(TextLineReader *self)
{
    const bool result = self->ReadEquals();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x58B400 (stdcall, two arguments: the reader and the output byte; ret 8; guess: ReadStandalone): the keyword
 * "standalone" (0x58AD30, thiscall, the reader in ecx); if it is missing its raw eax is the result. Else a quote (' or ")
 * is read, else error 0x15 (0x58AA20). Then "yes" (0x58AB50) stores 1 in the output byte, else "no" stores 0, else error
 * 0x16. The same quote must follow, else error 0x16. The result is 1 (the upper bits of eax are not reproduced). */
uint32_t CC_STDCALL S4R_TextLineReader_ReadStandalone(TextLineReader *self, uint8_t *out)
{
    using Keyword = uint32_t (CC_THISCALL *)(void *, const char *);
    const auto matchKeyword = reinterpret_cast<Keyword>(0x0058AD30u);

    const uint32_t hasKeyword = matchKeyword(self, "standalone");
    if ((hasKeyword & 0xFFu) == 0) {
        return hasKeyword;
    }
    const uint8_t quote = self->NextChar();
    if (quote != '\'' && quote != '"') {
        self->RaiseError(0x15);
    }
    if (self->MatchKeyword("yes")) {
        *out = 1;
    } else if (self->MatchKeyword("no")) {
        *out = 0;
    } else {
        self->RaiseError(0x16);
    }
    if (self->NextChar() != quote) {
        self->RaiseError(0x16);
    }
    return 1u;
}

/* 0x58B560 (thiscall, one argument: the reader; ret 4; guess: ReadRepeated): 0x58B490 (thiscall, the owner in ecx and the
 * reader as its argument; it has an SEH frame and is not rebuilt) is called, and called again while its al is not 0. The
 * eax of the last call is the result. */
uint32_t CC_THISCALL S4R_TextLineReader_ReadRepeated(void *owner, TextLineReader *self)
{
    using Step = uint32_t (CC_THISCALL *)(void *, TextLineReader *);
    const auto step = reinterpret_cast<Step>(0x0058B490u);
    uint32_t result = step(owner, self);
    while ((result & 0xFFu) != 0) {
        result = step(owner, self);
    }
    return result;
}
