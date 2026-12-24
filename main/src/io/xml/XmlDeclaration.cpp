/**
 * @file XmlDeclaration.cpp
 * @brief XmlDeclaration: the XML declaration of a document (guess; see XmlDeclaration.hpp)
 * @details
 *   Functions 0x58B150, 0x58B1D0, 0x58B240, 0x58B2F0 and 0x58B360 of S4_Main.exe. Calls to the reader's members
 *   (TextLineReader.cpp) are direct. Two original helpers are still called by their address:
 *   0x58AD30 (keyword followed by '=': SkipBlanks, MatchKeyword, ReadEquals; error 3 through RaiseError) and
 *   0x58DFF0 (the string helper that assigns the span from the saved start to the reader's position minus a trim count).
 *   0x58AD30 and 0x58DFF0 have no rebuilt version yet.
 */

#include "io/xml/XmlDeclaration.hpp"
#include "io/xml/TextSpanState.hpp"
#include "io/TextLineReader.hpp"

namespace io {
namespace xml {

namespace {

/* 0x58AD30 (thiscall, one argument: the keyword; ret 4; bool in al): not rebuilt yet */
bool KeywordEquals(TextLineReader *reader, const char *keyword)
{
    using KeywordFn = bool (CC_THISCALL *)(TextLineReader *, const char *);
    return reinterpret_cast<KeywordFn>(0x0058AD30u)(reader, keyword);
}

/* 0x58DFF0 (thiscall, the span state in ecx, two arguments: the output string, the trim count; ret 8): not rebuilt yet.
 * The span is the text from state->start to reader->pos minus the trim count; it is assigned to the output string. */
void AssignSpan(TextSpanState *state, msvc6::MsvcString *out, uint32_t trim)
{
    using SpanAssignFn = void (CC_THISCALL *)(TextSpanState *, msvc6::MsvcString *, uint32_t);
    reinterpret_cast<SpanAssignFn>(0x0058DFF0u)(state, out, trim);
}

bool IsLetter(uint8_t c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

bool IsDigit(uint8_t c)
{
    return c >= '0' && c <= '9';
}

/* letters, digits, '_', '.', ':', '-' (0x58B240, both the first character and the rest) */
bool IsNameChar(uint8_t c)
{
    return IsLetter(c) || IsDigit(c) || c == '_' || c == '.' || c == ':' || c == '-';
}

/* letters, digits, '_', '.', '-' (0x58B360, the rest of an EncName; no colon) */
bool IsEncNameRestChar(uint8_t c)
{
    return IsLetter(c) || IsDigit(c) || c == '_' || c == '.' || c == '-';
}

} // namespace

/*
 * 0x58B150 (thiscall, one argument: the reader; ret 4):
 *   if !MatchKeyword("<?xml") return false
 *   if !ReadVersionInfo(reader, &version) RaiseError(0x11)
 *   ReadEncodingDecl(reader, &encoding)                 (the result is not checked)
 *   ReadStandalone(reader, &standalone)                 (0x58B400; the result is not checked)
 *   SkipBlanks()                                        (the result is not checked)
 *   if !MatchKeyword("?>") RaiseError(0x12)
 *   return true
 */
bool XmlDeclaration::Read(TextLineReader *reader)
{
    if (!reader->MatchKeyword("<?xml")) {
        return false;
    }
    if (!ReadVersionInfo(reader, &version)) {
        reader->RaiseError(0x11);
    }
    ReadEncodingDecl(reader, &encoding);
    S4R_TextLineReader_ReadStandalone(reader, &standalone);
    reader->SkipBlanks();
    if (!reader->MatchKeyword("?>")) {
        reader->RaiseError(0x12);
    }
    return true;
}

/*
 * 0x58B1D0 (stdcall, two arguments: the reader, the output string; ret 8):
 *   if !KeywordEquals("version") return false
 *   quote = NextChar(); if quote is not ' or " RaiseError(0x11)
 *   if !ReadVersionNumber(reader, out) RaiseError(0x11)
 *   if NextChar() != quote RaiseError(0x11)
 *   return true
 */
bool XmlDeclaration::ReadVersionInfo(TextLineReader *reader, msvc6::MsvcString *out)
{
    if (!KeywordEquals(reader, "version")) {
        return false;
    }
    const uint8_t quote = reader->NextChar();
    if (quote != '\'' && quote != '"') {
        reader->RaiseError(0x11);
    }
    if (!ReadVersionNumber(reader, out)) {
        reader->RaiseError(0x11);
    }
    if (reader->NextChar() != quote) {
        reader->RaiseError(0x11);
    }
    return true;
}

/*
 * 0x58B240 (stdcall, two arguments: the reader, the output string; ret 8):
 *   state = {reader, pos, line, column} before the first character
 *   if !IsNameChar(NextChar()) { StepBack(); return false }
 *   while IsNameChar(NextChar()) {}
 *   StepBack()                                           (the first character that is not a name character)
 *   AssignSpan(state, out, 0)                            (0x58DFF0)
 *   return true
 */
bool XmlDeclaration::ReadVersionNumber(TextLineReader *reader, msvc6::MsvcString *out)
{
    TextSpanState state{reader, reader->pos, reader->line, reader->column};
    if (!IsNameChar(reader->NextChar())) {
        reader->StepBack();
        return false;
    }
    for (;;) {
        if (!IsNameChar(reader->NextChar())) {
            break;
        }
    }
    reader->StepBack();
    AssignSpan(&state, out, 0u);
    return true;
}

/*
 * 0x58B2F0 (stdcall, two arguments: the reader, the output string; ret 8):
 *   if !KeywordEquals("encoding") return false
 *   quote = NextChar(); if quote is not ' or " RaiseError(0x13)
 *   if !ReadEncName(reader, out) RaiseError(0x14)
 *   if NextChar() != quote RaiseError(0x14)
 *   return true
 */
bool XmlDeclaration::ReadEncodingDecl(TextLineReader *reader, msvc6::MsvcString *out)
{
    if (!KeywordEquals(reader, "encoding")) {
        return false;
    }
    const uint8_t quote = reader->NextChar();
    if (quote != '\'' && quote != '"') {
        reader->RaiseError(0x13);
    }
    if (!ReadEncName(reader, out)) {
        reader->RaiseError(0x14);
    }
    if (reader->NextChar() != quote) {
        reader->RaiseError(0x14);
    }
    return true;
}

/*
 * 0x58B360 (stdcall, two arguments: the reader, the output string; ret 8):
 *   state = {reader, pos, line, column} before the first character
 *   if !IsLetter(NextChar()) { StepBack(); return false }
 *   while IsEncNameRestChar(NextChar()) {}
 *   StepBack()
 *   AssignSpan(state, out, 0)                            (0x58DFF0)
 *   return true
 */
bool XmlDeclaration::ReadEncName(TextLineReader *reader, msvc6::MsvcString *out)
{
    TextSpanState state{reader, reader->pos, reader->line, reader->column};
    if (!IsLetter(reader->NextChar())) {
        reader->StepBack();
        return false;
    }
    for (;;) {
        if (!IsEncNameRestChar(reader->NextChar())) {
            break;
        }
    }
    reader->StepBack();
    AssignSpan(&state, out, 0u);
    return true;
}

/* thunks: the original calling conventions (the callee pops its arguments; ecx is not used by the
 * stdcall functions and is ignored) */
bool CC_THISCALL S4R_XmlDeclaration_Read(XmlDeclaration *self, TextLineReader *reader)
{
    const bool result = self->Read(reader);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_STDCALL S4R_XmlDeclaration_ReadVersionInfo(TextLineReader *reader, msvc6::MsvcString *out)
{
    const bool result = XmlDeclaration::ReadVersionInfo(reader, out);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_STDCALL S4R_XmlDeclaration_ReadVersionNumber(TextLineReader *reader, msvc6::MsvcString *out)
{
    const bool result = XmlDeclaration::ReadVersionNumber(reader, out);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_STDCALL S4R_XmlDeclaration_ReadEncodingDecl(TextLineReader *reader, msvc6::MsvcString *out)
{
    const bool result = XmlDeclaration::ReadEncodingDecl(reader, out);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_STDCALL S4R_XmlDeclaration_ReadEncName(TextLineReader *reader, msvc6::MsvcString *out)
{
    const bool result = XmlDeclaration::ReadEncName(reader, out);
    S4R_NO_TAIL_JUMP();
    return result;
}

} // namespace xml
} // namespace io
