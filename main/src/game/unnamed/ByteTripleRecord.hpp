/* game/unnamed/ByteTripleRecord.hpp - a record with three bytes that are set from two pointers and one value (no class is known; the name
 * describes the fields). The original 0x496410 (thiscall, three stack arguments: a pointer to a byte, a byte value, a pointer to a byte;
 * ret 0xc; returns this). It stores *third at +0, *first at +1 and the value at +8, then calls 0x496B40 (thiscall, no arguments, plain
 * ret) on the record. The bytes +2..+7 are not written here. */
#ifndef S4R_GAME_UNNAMED_BYTETRIPLERECORD_HPP
#define S4R_GAME_UNNAMED_BYTETRIPLERECORD_HPP

#include "msvc6.h"

namespace game::unnamed {

struct ByteTripleRecord {
    uint8_t byteAtZero;           /* +0x00 */
    uint8_t byteAtOne;            /* +0x01 */
    uint8_t unknown02[6];         /* +0x02 */
    uint8_t byteAtEight;          /* +0x08 */

    /* 0x496410: byteAtZero = *thirdSource; byteAtEight = secondByte; byteAtOne = *firstSource; then 0x496B40 on this; returns this */
    ByteTripleRecord *Initialise(const void *firstSource, uint32_t secondByte, const void *thirdSource);
};

static_assert(offsetof(ByteTripleRecord, byteAtZero) == 0x00, "ByteTripleRecord::byteAtZero");
static_assert(offsetof(ByteTripleRecord, byteAtOne) == 0x01, "ByteTripleRecord::byteAtOne");
static_assert(offsetof(ByteTripleRecord, byteAtEight) == 0x08, "ByteTripleRecord::byteAtEight");

} /* namespace game::unnamed */

/* hook entry (thiscall, three stack arguments; ret 0xc; returns this in eax) */
void *CC_THISCALL S4R_ByteTripleRecord_Initialise_496410(void *self, const void *firstSource, uint32_t secondByte, const void *thirdSource); /* 0x496410 */

#endif
