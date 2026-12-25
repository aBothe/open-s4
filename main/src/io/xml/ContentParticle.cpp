/**
 * @file ContentParticle.cpp
 * @brief ContentParticle: one content particle of an <!ELEMENT> content model (see ContentParticle.hpp)
 */

#include "io/xml/ContentParticle.hpp"
#include "io/xml/ElementContentModel.hpp"
#include "io/xml/ReadNameSlot.hpp"

namespace io {
namespace xml {

/*
 * Original code (0x58BC90, thiscall, the owner in ecx, one argument: the reader; ret 4; bool in al):
 *   slot = { flag = low byte of reader }
 *   if !ReadName(slot) and !ReadGroup(owner, reader) return false     (the group call: 0x58BBF0)
 *   c = NextChar()
 *   if c is not '*' (0x2A), '+' (0x2B) or '?' (0x3F): StepBack()
 *   return true                                                        (slot released on every path)
 */
bool ContentParticle::ReadContentParticle(void *owner, TextLineReader *reader)
{
    ReadNameSlot slot(ReadNameSlot::FlagFromReader(reader));
    if (!CallReadName(reader, &slot)) {
        if (!ElementContentModel::ReadGroup(owner, reader)) {
            return false;
        }
    }
    const uint8_t c = reader->NextChar();
    const bool suffix = (c == '*') || (c == '+') || (c == '?');
    if (!suffix) {
        reader->StepBack();
    }
    return true;
}

bool CC_THISCALL S4R_ContentParticle_ReadContentParticle(void *owner, TextLineReader *reader)
{
    const bool result = ContentParticle::ReadContentParticle(owner, reader);
    S4R_NO_TAIL_JUMP();
    return result;
}

} // namespace xml
} // namespace io
