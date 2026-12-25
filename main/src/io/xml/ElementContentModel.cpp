/**
 * @file ElementContentModel.cpp
 * @brief ElementContentModel: the content model parsers of an <!ELEMENT> declaration (guess; see ElementContentModel.hpp)
 * @details
 *   Functions 0x58B8C0, 0x58B910, 0x58BA00, 0x58BBB0 and 0x58BBF0 of S4_Main.exe. The keyword, blank and character helpers are the
 *   rebuilt TextLineReader members. Still original, called by their address: 0x58BA50, 0x58BC90, 0x58BD90, 0x58C4C0, 0x58C8F0.
 */

#include "io/xml/ElementContentModel.hpp"
#include "io/xml/ReadNameSlot.hpp"

namespace io {
namespace xml {

namespace {

/* 0x58B910 (ELEMENT declaration; thiscall, the owner in ecx, one argument: the reader; ret 4; bool in al): not rebuilt (SEH frame) */
using ElementDeclFn = bool (CC_THISCALL *)(void *, TextLineReader *);
/* 0x58BD90, 0x58C4C0 and 0x58C8F0 (the other declaration kinds; same convention): not rebuilt */
using OtherDeclFn = bool (CC_THISCALL *)(void *, TextLineReader *);
using SecondDeclFn = bool (CC_THISCALL *)(void *, TextLineReader *);
using ThirdDeclFn = bool (CC_THISCALL *)(void *, TextLineReader *);
/* 0x58BA50 (mixed content; thiscall, the owner in ecx, one argument: the reader; ret 4; bool in al): not rebuilt */
using MixedContentFn = bool (CC_THISCALL *)(void *, TextLineReader *);
/* 0x58BC90 (content particle; thiscall, the owner in ecx, one argument: the reader; ret 4; bool in al): not rebuilt */
using ContentParticleFn = bool (CC_THISCALL *)(void *, TextLineReader *);

/* the ELEMENT keyword is tried first in 0x58B8C0 (0x58B910), then the other kinds */
bool CallElementDecl(void *owner, TextLineReader *reader)
{
    return reinterpret_cast<ElementDeclFn>(0x0058B910u)(owner, reader);
}

bool CallOtherDecl(void *owner, TextLineReader *reader)
{
    return reinterpret_cast<OtherDeclFn>(0x0058BD90u)(owner, reader);
}

bool CallSecondDecl(void *owner, TextLineReader *reader)
{
    return reinterpret_cast<SecondDeclFn>(0x0058C4C0u)(owner, reader);
}

bool CallThirdDecl(void *owner, TextLineReader *reader)
{
    return reinterpret_cast<ThirdDeclFn>(0x0058C8F0u)(owner, reader);
}

bool CallMixedContent(void *owner, TextLineReader *reader)
{
    return reinterpret_cast<MixedContentFn>(0x0058BA50u)(owner, reader);
}

bool CallContentParticle(void *owner, TextLineReader *reader)
{
    return reinterpret_cast<ContentParticleFn>(0x0058BC90u)(owner, reader);
}

} // namespace

/*
 * Original code (0x58B8C0, thiscall, one argument: the reader; ret 4; bool in al):
 *   if ELEMENT(owner, reader) return true      (0x58B910)
 *   if (0x58BD90)(owner, reader) return true
 *   if (0x58C4C0)(owner, reader) return true
 *   if (0x58C8F0)(owner, reader) return true
 *   return false
 */
bool ElementContentModel::ReadMarkupDecl(void *owner, TextLineReader *reader)
{
    if (CallElementDecl(owner, reader)) {
        return true;
    }
    if (CallOtherDecl(owner, reader)) {
        return true;
    }
    if (CallSecondDecl(owner, reader)) {
        return true;
    }
    if (CallThirdDecl(owner, reader)) {
        return true;
    }
    return false;
}

/*
 * Original code (0x58B910, thiscall, the owner in ecx, one argument: the reader; ret 4; bool in al; SEH frame):
 *   if !MatchKeyword("<!ELEMENT") return false                 (0x58AB50; no object exists yet)
 *   name = empty slot; the flag byte is the low byte of the reader (no reader reads it back)
 *   if !SkipBlanks() RaiseError(0x1D)                          (0x58AD90)
 *   if !ReadName(&name) RaiseError(0x1D)                        (0x58AE20)
 *   if !SkipBlanks() RaiseError(0x1D)
 *   if !ReadContentSpec(owner, reader) RaiseError(0x1D)         (0x58BA00)
 *   SkipBlanks()
 *   if NextChar() != '>' RaiseError(0x1D)                       (0x58AAB0)
 *   release name (the normal path and the unwind path both release it); return true
 * RaiseError throws, so the steps after a failed check never run.
 */
bool ElementContentModel::ReadElementDecl(void *owner, TextLineReader *reader)
{
    if (!reader->MatchKeyword("<!ELEMENT")) {
        return false;
    }
    ReadNameSlot name(ReadNameSlot::FlagFromReader(reader));
    if (!reader->SkipBlanks()) {
        reader->RaiseError(0x1D);
    }
    if (!CallReadName(reader, &name)) {
        reader->RaiseError(0x1D);
    }
    if (!reader->SkipBlanks()) {
        reader->RaiseError(0x1D);
    }
    if (!ReadContentSpec(owner, reader)) {
        reader->RaiseError(0x1D);
    }
    reader->SkipBlanks();
    if (reader->NextChar() != '>') {
        reader->RaiseError(0x1D);
    }
    return true;
}

/*
 * Original code (0x58BA00, thiscall, one argument: the reader; ret 4; bool in al):
 *   if reader->MatchKeyword("EMPTY") return true   (keyword at 0x666AB0)
 *   if reader->MatchKeyword("ANY") return true     (keyword at 0x666AAC)
 *   if (0x58BA50)(owner, reader) return true
 *   if (0x58BBB0)(owner, reader) return true       (ReadGroupWithSuffix)
 *   return false
 */
bool ElementContentModel::ReadContentSpec(void *owner, TextLineReader *reader)
{
    if (reader->MatchKeyword("EMPTY")) {
        return true;
    }
    if (reader->MatchKeyword("ANY")) {
        return true;
    }
    if (CallMixedContent(owner, reader)) {
        return true;
    }
    if (ReadGroupWithSuffix(owner, reader)) {
        return true;
    }
    return false;
}

/*
 * Original code (0x58BBB0, thiscall, one argument: the reader; ret 4; bool in al):
 *   if !ReadGroup(owner, reader) return false       (0x58BBF0; the second argument is the address of the reader slot, never read)
 *   c = NextChar()
 *   if c is not '*' (0x2A), '+' (0x2B) or '?' (0x3F): StepBack()
 *   return true
 */
bool ElementContentModel::ReadGroupWithSuffix(void *owner, TextLineReader *reader)
{
    if (!ReadGroup(owner, reader)) {
        return false;
    }
    const uint8_t c = reader->NextChar();
    const bool suffix = (c == '*') || (c == '+') || (c == '?');
    if (!suffix) {
        reader->StepBack();
    }
    return true;
}

/*
 * Original code (0x58BBF0, thiscall, the reader and one unused argument; ret 8; bool in al):
 *   if !NextCharIs('(') return false
 *   SkipBlanks()
 *   if !ReadContentParticle(owner, reader) RaiseError(0x20)          (0x58BC90)
 *   SkipBlanks()
 *   c = NextChar(); separator = c
 *   if c == ')' return true
 *   loop:
 *     if c == 0 RaiseError(1)
 *     if c != separator RaiseError(separator == '|' ? 0x1E : 0x1F)
 *     SkipBlanks()
 *     if !ReadContentParticle(owner, reader) RaiseError(0x20)
 *     SkipBlanks()
 *     c = NextChar()
 *     if c == ')' return true
 *     goto loop
 */
bool ElementContentModel::ReadGroup(void *owner, TextLineReader *reader)
{
    if (!reader->NextCharIs('(')) {
        return false;
    }
    reader->SkipBlanks();
    if (!CallContentParticle(owner, reader)) {
        reader->RaiseError(0x20);
    }
    reader->SkipBlanks();

    uint8_t c = reader->NextChar();
    const uint8_t separator = c;
    if (c == ')') {
        return true;
    }
    for (;;) {
        if (c == 0) {
            reader->RaiseError(1);
        }
        if (c != separator) {
            reader->RaiseError(separator == '|' ? 0x1E : 0x1F);
        }
        reader->SkipBlanks();
        if (!CallContentParticle(owner, reader)) {
            reader->RaiseError(0x20);
        }
        reader->SkipBlanks();
        c = reader->NextChar();
        if (c == ')') {
            return true;
        }
    }
}

bool CC_THISCALL S4R_ElementContentModel_ReadElementDecl(void *owner, TextLineReader *reader)
{
    const bool result = ElementContentModel::ReadElementDecl(owner, reader);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_ElementContentModel_ReadMarkupDecl(void *owner, TextLineReader *reader)
{
    const bool result = ElementContentModel::ReadMarkupDecl(owner, reader);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_ElementContentModel_ReadContentSpec(void *owner, TextLineReader *reader)
{
    const bool result = ElementContentModel::ReadContentSpec(owner, reader);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_ElementContentModel_ReadGroupWithSuffix(void *owner, TextLineReader *reader)
{
    const bool result = ElementContentModel::ReadGroupWithSuffix(owner, reader);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_ElementContentModel_ReadGroup(void *owner, TextLineReader *reader, uint32_t unused)
{
    /* the second stack argument is never read by the original */
    (void)unused;
    const bool result = ElementContentModel::ReadGroup(owner, reader);
    S4R_NO_TAIL_JUMP();
    return result;
}

} // namespace xml
} // namespace io
