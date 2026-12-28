/* game/unnamed/DwordByteRecord.hpp - a record whose first dword and the byte at +4 are set from two separate sources (no class is known for
 * it; the name describes the fields that this code writes). The original 0x48E290 (thiscall, two stack arguments: a pointer to a dword
 * and a pointer to a byte; ret 8; the record is returned in eax). The other bytes of the record are not written here. */
#ifndef S4R_GAME_UNNAMED_DWORDBYTERECORD_HPP
#define S4R_GAME_UNNAMED_DWORDBYTERECORD_HPP

#include "msvc6.h"

namespace game::unnamed {

struct DwordByteRecord {
    uint32_t firstDword;  /* +0x00 */
    uint8_t  byteAtFour;  /* +0x04 */

    /* 0x48E290: firstDword = *dwordSource; byteAtFour = *byteSource; returns this. */
    DwordByteRecord *AssignFromParts(const void *dwordSource, const void *byteSource);
};

static_assert(offsetof(DwordByteRecord, firstDword) == 0x00, "DwordByteRecord::firstDword");
static_assert(offsetof(DwordByteRecord, byteAtFour) == 0x04, "DwordByteRecord::byteAtFour");

} /* namespace game::unnamed */

/* hook entry (thiscall, two stack arguments; ret 8; returns this in eax) */
game::unnamed::DwordByteRecord *CC_THISCALL S4R_DwordByteRecord_AssignFromParts_48E290(void *self, const void *dwordSource, const void *byteSource); /* 0x48E290 */

#endif
