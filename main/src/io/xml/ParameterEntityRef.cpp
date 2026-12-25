/**
 * @file ParameterEntityRef.cpp
 * @brief ParameterEntityRef: a parameter entity reference '%' name ';' (see ParameterEntityRef.hpp)
 */

#include "io/xml/ParameterEntityRef.hpp"
#include "io/xml/ReadNameSlot.hpp"

namespace io {
namespace xml {

/*
 * Original code (0x58B6F0, thiscall, the owner unused, one argument: the reader; ret 4; bool in al):
 *   if !NextCharIs('%') return false
 *   slot = { flag = low byte of reader }
 *   if !ReadName(slot) or !NextCharIs(';') RaiseError(0x1B)
 *   return true                                    (slot released)
 */
bool ParameterEntityRef::ReadParameterEntityRef(void *owner, TextLineReader *reader)
{
    (void)owner;
    if (!reader->NextCharIs('%')) {
        return false;
    }
    ReadNameSlot slot(ReadNameSlot::FlagFromReader(reader));
    if (!CallReadName(reader, &slot) || !reader->NextCharIs(';')) {
        reader->RaiseError(0x1B);
    }
    return true;
}

bool CC_THISCALL S4R_ParameterEntityRef_ReadParameterEntityRef(void *owner, TextLineReader *reader)
{
    const bool result = ParameterEntityRef::ReadParameterEntityRef(owner, reader);
    S4R_NO_TAIL_JUMP();
    return result;
}

} // namespace xml
} // namespace io
