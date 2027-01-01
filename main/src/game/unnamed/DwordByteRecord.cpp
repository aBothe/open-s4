/**
 * @file DwordByteRecord.cpp
 * @brief game::unnamed::DwordByteRecord (DwordByteRecord.hpp): sets the dword and the byte of the record from two sources.
 */
#include "msvc6.h"
#include "game/unnamed/DwordByteRecord.hpp"

namespace game::unnamed {

/* 0x48E290 (thiscall; ret 8): eax = this; ecx = dwordSource; [this] = [ecx]; ecx = byteSource; [this+4] = byte [ecx]; eax is kept as this */
DwordByteRecord *DwordByteRecord::AssignFromParts(const void *dwordSource, const void *byteSource)
{
    firstDword = *static_cast<const uint32_t *>(dwordSource);
    byteAtFour = *static_cast<const uint8_t *>(byteSource);
    return this;
}

} /* namespace game::unnamed */

game::unnamed::DwordByteRecord *CC_THISCALL S4R_DwordByteRecord_AssignFromParts_48E290(void *self, const void *dwordSource, const void *byteSource)
{
    game::unnamed::DwordByteRecord *record = static_cast<game::unnamed::DwordByteRecord *>(self);
    game::unnamed::DwordByteRecord *result = record->AssignFromParts(dwordSource, byteSource);
    S4R_NO_TAIL_JUMP();
    return result;
}
