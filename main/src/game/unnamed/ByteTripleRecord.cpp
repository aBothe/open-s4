/**
 * @file ByteTripleRecord.cpp
 * @brief game::unnamed::ByteTripleRecord::Initialise (ByteTripleRecord.hpp): sets three bytes and calls 0x496B40 on the record.
 */
#include "msvc6/StringMap.hpp"
#include "msvc6.h"
#include "game/unnamed/ByteTripleRecord.hpp"

namespace game::unnamed {

/* 0x496410 (thiscall; ret 0xc): esi = this; [this] = byte [third]; cl = low byte of the value argument; [this+8] = cl;
 * al = byte [first]; [this+1] = al; ecx = this; call 0x496B40 (plain ret, no stack arguments) */
ByteTripleRecord *ByteTripleRecord::Initialise(const void *firstSource, uint32_t secondByte, const void *thirdSource)
{
    byteAtZero = *static_cast<const uint8_t *>(thirdSource);
    byteAtEight = static_cast<uint8_t>(secondByte);
    byteAtOne = *static_cast<const uint8_t *>(firstSource);
    msvc6::NameMap::Init(*reinterpret_cast<msvc6::NameMap::Map *>(this));
    return this;
}

} /* namespace game::unnamed */

void *CC_THISCALL S4R_ByteTripleRecord_Initialise_496410(void *self, const void *firstSource, uint32_t secondByte, const void *thirdSource)
{
    game::unnamed::ByteTripleRecord *record = static_cast<game::unnamed::ByteTripleRecord *>(self);
    game::unnamed::ByteTripleRecord *result = record->Initialise(firstSource, secondByte, thirdSource);
    S4R_NO_TAIL_JUMP();
    return result;
}
