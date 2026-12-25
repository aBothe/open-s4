/**
 * @file MixedContent.cpp
 * @brief MixedContent: the mixed content of an <!ELEMENT> content model (see MixedContent.hpp)
 */

#include "io/xml/MixedContent.hpp"
#include "io/xml/ReadNameSlot.hpp"

namespace io {
namespace xml {

/*
 * Original code (0x58BA50, thiscall, the owner unused, one argument: the reader; ret 4; bool in al):
 *   save pos, line, column
 *   if !NextCharIs('(') return false                       (no state restore: NextCharIs restores its own step)
 *   SkipBlanks()
 *   if !MatchKeyword("#PCDATA") { restore pos, line, column; return false }
 *   SkipBlanks()
 *   if MatchKeyword(")*") return true
 *   if NextCharIs(')') return true
 *   slot = { flag = low byte of reader }
 *   loop:
 *     if !NextCharIs('|') RaiseError(0x1E)
 *     slot: release, zero, flag = low byte of reader
 *     SkipBlanks(); ReadName(slot) (result not tested); SkipBlanks()
 *     if MatchKeyword(")*") return true           (slot released)
 *     slot: release
 *     goto loop
 */
bool MixedContent::ReadMixedContent(void *owner, TextLineReader *reader)
{
    (void)owner;
    uint8_t *const savedPos = reader->pos;
    const uint32_t savedLine = reader->line;
    const uint32_t savedColumn = reader->column;

    if (!reader->NextCharIs('(')) {
        return false;
    }
    reader->SkipBlanks();
    if (!reader->MatchKeyword("#PCDATA")) {
        reader->pos = savedPos;
        reader->line = savedLine;
        reader->column = savedColumn;
        return false;
    }
    reader->SkipBlanks();
    if (reader->MatchKeyword(")*")) {
        return true;
    }
    if (reader->NextCharIs(')')) {
        return true;
    }

    ReadNameSlot slot(ReadNameSlot::FlagFromReader(reader));
    for (;;) {
        if (!reader->NextCharIs('|')) {
            reader->RaiseError(0x1E);
        }
        slot.Reset(ReadNameSlot::FlagFromReader(reader));
        reader->SkipBlanks();
        CallReadName(reader, &slot);
        reader->SkipBlanks();
        if (reader->MatchKeyword(")*")) {
            return true;
        }
        slot.Release();
    }
}

bool CC_THISCALL S4R_MixedContent_ReadMixedContent(void *owner, TextLineReader *reader)
{
    const bool result = MixedContent::ReadMixedContent(owner, reader);
    S4R_NO_TAIL_JUMP();
    return result;
}

} // namespace xml
} // namespace io
