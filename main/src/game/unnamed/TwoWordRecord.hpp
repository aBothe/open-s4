/* game/unnamed/TwoWordRecord.hpp - a 0x24-byte record with two words (no class name is known; the name describes the layout). It is
   built by 0x497020 (stdcall, two stack arguments, ret 8): new(0x24), the first argument at +0x04, the second at +0x20, and the
   record is returned. The other bytes are not written by the constructor. */
#ifndef S4R_GAME_UNNAMED_TWOWORDRECORD_HPP
#define S4R_GAME_UNNAMED_TWOWORDRECORD_HPP

#include "msvc6.h"

namespace game::unnamed {

struct TwoWordRecord {
    uint8_t  unknown00[4];  /* +0x00 */
    uint32_t firstWord;     /* +0x04 */
    uint8_t  unknown08[0x18]; /* +0x08 */
    uint32_t secondWord;    /* +0x20 */
};

static_assert(sizeof(TwoWordRecord) == 0x24, "TwoWordRecord is 0x24 bytes");
static_assert(offsetof(TwoWordRecord, firstWord) == 0x04, "TwoWordRecord::firstWord");
static_assert(offsetof(TwoWordRecord, secondWord) == 0x20, "TwoWordRecord::secondWord");

} /* namespace game::unnamed */

/* hook thunk of the constructor 0x497020 (stdcall, two stack arguments; ret 8; returns the record in eax) */
game::unnamed::TwoWordRecord *CC_STDCALL S4R_TwoWordRecord_Construct(uint32_t firstWord, uint32_t secondWord);

#endif
