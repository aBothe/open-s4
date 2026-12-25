/* game/CountedHandle.hpp - CountedHandle (the name is a guess: a block whose data pointer is released through a count byte
 * placed just before the data). The layout is from 0x589AC0: the word at +0 is not used here, the data pointer at +4 (its
 * byte at data - 1 is the count), and the words at +8 and +0xC are cleared by the release. Namespace game.
 */
#ifndef S4R_GAME_COUNTEDHANDLE_HPP
#define S4R_GAME_COUNTEDHANDLE_HPP

#include "msvc6.h"

namespace game {

struct CountedHandle {
    uint32_t reserved;    /* +0 */
    uint8_t *data;        /* +4: the data; the count byte is at data - 1 (0 when there is no data) */
    uint32_t extra8;      /* +8 */
    uint32_t extraC;      /* +0xC */
};

static_assert(sizeof(CountedHandle) == 0x10, "CountedHandle has 0x10 bytes");

} /* namespace game */

/* 0x589AC0 (thiscall, one stack argument: the flags, bit 0 frees this; ret 4; returns this): Release. When there is data the
   count byte before it is decremented, or the data block is freed when the count is 0 or 0xFF. The data and the two words
   at +8 and +0xC are cleared. */
void *CC_THISCALL S4R_CountedHandle_Release(game::CountedHandle *self, uint8_t flags);

#endif
