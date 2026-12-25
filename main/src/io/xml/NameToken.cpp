/**
 * @file NameToken.cpp
 * @brief NameToken: the XML name readers ReadName (0x58AE20) and ReadNmtoken (0x58AEE0) (see NameToken.hpp)
 */

#include "io/xml/NameToken.hpp"

namespace io {
namespace xml {

namespace {

/* 0x58DFF0 (thiscall, this = the saved frame, two stack arguments: the out slot and a false flag; ret 8; no result used) */
using AssignSpanFn = void(CC_THISCALL *)(void *, ReadNameSlot *, bool);

} // namespace

/*
 * Original code (0x58AE20, thiscall, the reader in ecx, one argument: the out slot; ret 4; bool in al):
 *   frame = { reader, pos, line, column }                (saved before the first character is read)
 *   c = NextChar()
 *   if !(letter or '_' or ':') { StepBack(); return false }
 *   while IsNameChar(c): c = NextChar()
 *   StepBack()
 *   assign text from frame.pos to reader.pos to out      (0x58DFF0 with this = &frame, out, false)
 *   return true
 */
bool NameToken::ReadName(TextLineReader *reader, ReadNameSlot *out)
{
    SavedSpan span{reader, reader->pos, reader->line, reader->column};
    const uint8_t first = reader->NextChar();
    if (!IsNameStartChar(first)) {
        reader->StepBack();
        return false;
    }
    uint8_t c = first;
    while (IsNameChar(c)) {
        c = reader->NextChar();
    }
    reader->StepBack();
    AssignSpan(&span, out);
    return true;
}

/*
 * Original code (0x58AEE0, thiscall, the reader in ecx, one argument: the out slot; ret 4; bool in al):
 *   frame = { reader, pos, line, column }
 *   c = NextChar()
 *   if !IsNameChar(c) { StepBack(); return false }
 *   while IsNameChar(c): c = NextChar()
 *   StepBack()
 *   assign text from frame.pos to reader.pos to out      (0x58DFF0 with this = &frame, out, false)
 *   return true
 */
bool NameToken::ReadNmtoken(TextLineReader *reader, ReadNameSlot *out)
{
    SavedSpan span{reader, reader->pos, reader->line, reader->column};
    const uint8_t first = reader->NextChar();
    if (!IsNameChar(first)) {
        reader->StepBack();
        return false;
    }
    uint8_t c = first;
    while (IsNameChar(c)) {
        c = reader->NextChar();
    }
    reader->StepBack();
    AssignSpan(&span, out);
    return true;
}

/* the start of a name: a letter, '_' or ':' */
bool NameToken::IsNameStartChar(uint8_t c)
{
    if (c >= 'a' && c <= 'z') {
        return true;
    }
    if (c >= 'A' && c <= 'Z') {
        return true;
    }
    return c == '_' || c == ':';
}

/* a character of a name: the start characters, digits, '.', '-', 0xB7 and the Latin-1 letters (0xC0-0xD6, 0xD8-0xF6, 0xF8-0xFF) */
bool NameToken::IsNameChar(uint8_t c)
{
    if (IsNameStartChar(c)) {
        return true;
    }
    if (c >= '0' && c <= '9') {
        return true;
    }
    if (c == '.' || c == '-' || c == 0xB7) {
        return true;
    }
    if ((c >= 0xC0 && c <= 0xD6) || (c >= 0xD8 && c <= 0xF6) || (c >= 0xF8)) {
        return true;
    }
    return false;
}

void NameToken::AssignSpan(SavedSpan *span, ReadNameSlot *out)
{
    reinterpret_cast<AssignSpanFn>(0x0058DFF0u)(span, out, false);
}

bool CC_THISCALL S4R_NameToken_ReadName(TextLineReader *reader, ReadNameSlot *out)
{
    const bool result = NameToken::ReadName(reader, out);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_NameToken_ReadNmtoken(TextLineReader *reader, ReadNameSlot *out)
{
    const bool result = NameToken::ReadNmtoken(reader, out);
    S4R_NO_TAIL_JUMP();
    return result;
}

} // namespace xml
} // namespace io
