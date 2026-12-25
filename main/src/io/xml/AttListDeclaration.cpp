/**
 * @file AttListDeclaration.cpp
 * @brief AttListDeclaration: the <!ATTLIST> declaration and its parts (see AttListDeclaration.hpp)
 */

#include "io/xml/AttListDeclaration.hpp"
#include "io/xml/ReadNameSlot.hpp"

namespace io {
namespace xml {

namespace {

/* 0x58C340 (the attribute default: #REQUIRED, #IMPLIED, #FIXED; thiscall, the owner in ecx, one argument: the reader; ret 4;
 * bool in al): not rebuilt, called by its address */
using AttDefaultFn = bool(CC_THISCALL *)(void *, TextLineReader *);

bool CallReadAttDefault(void *owner, TextLineReader *reader)
{
    return reinterpret_cast<AttDefaultFn>(0x0058C340u)(owner, reader);
}

} // namespace

/*
 * Original code (0x58BD90, thiscall, the owner in ecx, one argument: the reader; ret 4; bool in al):
 *   if !MatchKeyword("<!ATTLIST") return false
 *   slot = { flag = low byte of reader }
 *   if !SkipBlanks() or !ReadName(slot) RaiseError(0x21)
 *   while ReadAttDef(owner, reader) {}                                   (0x58BE80)
 *   SkipBlanks()                                                         (result not tested)
 *   if NextChar() != '>' RaiseError(0x21)
 *   return true                                                          (slot released)
 */
bool AttListDeclaration::ReadAttListDecl(void *owner, TextLineReader *reader)
{
    if (!reader->MatchKeyword("<!ATTLIST")) {
        return false;
    }
    ReadNameSlot slot(ReadNameSlot::FlagFromReader(reader));
    if (!reader->SkipBlanks() || !CallReadName(reader, &slot)) {
        reader->RaiseError(0x21);
    }
    while (ReadAttDef(owner, reader)) {
    }
    reader->SkipBlanks();
    if (reader->NextChar() != '>') {
        reader->RaiseError(0x21);
    }
    return true;
}

/*
 * Original code (0x58BE80, thiscall, the owner in ecx, one argument: the reader; ret 4; bool in al):
 *   save pos, line, column
 *   name slot (its flag byte is not read by anything: left zero)
 *   if !SkipBlanks() or !ReadName(slot) { restore pos, line, column; return false }
 *   if !SkipBlanks() or !ReadAttType(owner, reader) or !SkipBlanks() or !(0x58C340)(owner, reader) RaiseError(0x22)
 *   return true                                                          (slot released)
 */
bool AttListDeclaration::ReadAttDef(void *owner, TextLineReader *reader)
{
    uint8_t *const savedPos = reader->pos;
    const uint32_t savedLine = reader->line;
    const uint32_t savedColumn = reader->column;

    ReadNameSlot slot;
    if (!reader->SkipBlanks() || !CallReadName(reader, &slot)) {
        reader->pos = savedPos;
        reader->line = savedLine;
        reader->column = savedColumn;
        return false;
    }
    if (!reader->SkipBlanks() || !ReadAttType(owner, reader) || !reader->SkipBlanks()
        || !CallReadAttDefault(owner, reader)) {
        reader->RaiseError(0x22);
    }
    return true;
}

/*
 * Original code (0x58BF90, thiscall, the owner in ecx, one argument: the reader; ret 4; bool in al):
 *   for each keyword in CDATA, IDREFS, IDREF, ID, ENTITIES, ENTITY, NMTOKENS, NMTOKEN:
 *       if MatchKeyword(keyword) return true
 *   if ReadNotationType(owner, reader) return true      (0x58C040)
 *   return ReadEnumeration(owner, reader)                (0x58C1D0)
 */
bool AttListDeclaration::ReadAttType(void *owner, TextLineReader *reader)
{
    static const char *const kKeywords[] = {"CDATA", "IDREFS", "IDREF", "ID", "ENTITIES", "ENTITY", "NMTOKENS", "NMTOKEN"};
    for (const char *keyword : kKeywords) {
        if (reader->MatchKeyword(keyword)) {
            return true;
        }
    }
    if (ReadNotationType(owner, reader)) {
        return true;
    }
    return ReadEnumeration(owner, reader);
}

/*
 * Original code (0x58C040, thiscall, the owner unused, one argument: the reader; ret 4; bool in al):
 *   if !MatchKeyword("NOTATION") return false
 *   if !SkipBlanks() or !NextCharIs('(') RaiseError(0x23)
 *   SkipBlanks()
 *   slot = { flag = low byte of reader }; if !ReadName(slot) RaiseError(0x23)
 *   SkipBlanks()
 *   while NextCharIs('|'):
 *       SkipBlanks(); item = { flag }; if !ReadName(item) RaiseError(0x23); SkipBlanks()   (item released)
 *   if !NextCharIs(')') RaiseError(0x23)
 *   return true                                                          (slot released)
 */
bool AttListDeclaration::ReadNotationType(void *owner, TextLineReader *reader)
{
    (void)owner;
    if (!reader->MatchKeyword("NOTATION")) {
        return false;
    }
    if (!reader->SkipBlanks() || !reader->NextCharIs('(')) {
        reader->RaiseError(0x23);
    }
    reader->SkipBlanks();
    ReadNameSlot slot(ReadNameSlot::FlagFromReader(reader));
    if (!CallReadName(reader, &slot)) {
        reader->RaiseError(0x23);
    }
    reader->SkipBlanks();
    while (reader->NextCharIs('|')) {
        reader->SkipBlanks();
        ReadNameSlot item(ReadNameSlot::FlagFromReader(reader));
        if (!CallReadName(reader, &item)) {
            reader->RaiseError(0x23);
        }
        reader->SkipBlanks();
    }
    if (!reader->NextCharIs(')')) {
        reader->RaiseError(0x23);
    }
    return true;
}

/*
 * Original code (0x58C1D0, thiscall, the owner unused, one argument: the reader; ret 4; bool in al):
 *   if !NextCharIs('(') return false
 *   SkipBlanks()
 *   slot = { flag = low byte of reader }; if !Nmtoken(slot) RaiseError(0x24)
 *   SkipBlanks()
 *   while NextCharIs('|'):
 *       SkipBlanks(); item = { flag }; if !Nmtoken(item) RaiseError(0x24); SkipBlanks()   (item released)
 *   if !NextCharIs(')') RaiseError(0x24)
 *   return true                                                          (slot released)
 */
bool AttListDeclaration::ReadEnumeration(void *owner, TextLineReader *reader)
{
    (void)owner;
    if (!reader->NextCharIs('(')) {
        return false;
    }
    reader->SkipBlanks();
    ReadNameSlot slot(ReadNameSlot::FlagFromReader(reader));
    if (!CallReadNmtoken(reader, &slot)) {
        reader->RaiseError(0x24);
    }
    reader->SkipBlanks();
    while (reader->NextCharIs('|')) {
        reader->SkipBlanks();
        ReadNameSlot item(ReadNameSlot::FlagFromReader(reader));
        if (!CallReadNmtoken(reader, &item)) {
            reader->RaiseError(0x24);
        }
        reader->SkipBlanks();
    }
    if (!reader->NextCharIs(')')) {
        reader->RaiseError(0x24);
    }
    return true;
}

bool CC_THISCALL S4R_AttListDeclaration_ReadAttListDecl(void *owner, TextLineReader *reader)
{
    const bool result = AttListDeclaration::ReadAttListDecl(owner, reader);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_AttListDeclaration_ReadAttDef(void *owner, TextLineReader *reader)
{
    const bool result = AttListDeclaration::ReadAttDef(owner, reader);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_AttListDeclaration_ReadAttType(void *owner, TextLineReader *reader)
{
    const bool result = AttListDeclaration::ReadAttType(owner, reader);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_AttListDeclaration_ReadNotationType(void *owner, TextLineReader *reader)
{
    const bool result = AttListDeclaration::ReadNotationType(owner, reader);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_AttListDeclaration_ReadEnumeration(void *owner, TextLineReader *reader)
{
    const bool result = AttListDeclaration::ReadEnumeration(owner, reader);
    S4R_NO_TAIL_JUMP();
    return result;
}

} // namespace xml
} // namespace io
