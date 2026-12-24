/* game/ai/CBitCursor.hpp - CBitCursor (the name is a guess): a cursor over the bits of a 32-bit mask below a limit. Five dwords:
   the mask at +0x00, the start index at +0x04, the limit at +0x08 (the number of bits), the current index at +0x0C and the current
   bit (1 << index-1, as the original's shift-and-halve gives) at +0x10. Used by the iterator at 0x50C330 (not rebuilt). Namespace
   game::ai. */
#ifndef S4R_CBITCURSOR_HPP
#define S4R_CBITCURSOR_HPP

#include "msvc6.h"

namespace game::ai {

class CBitCursor {
public:
    uint32_t mask;      /* +0x00 */
    int32_t start;      /* +0x04 */
    int32_t limit;      /* +0x08 */
    int32_t index;      /* +0x0C */
    uint32_t bit;       /* +0x10 */

    /* 0x50BB00 (thiscall, one stack argument: the mask; ret 4): Init. Stores the mask, then start = the lowest index 1..8 whose bit
       (1 << (index - 1)) is set in the mask (0 when none), and limit = the highest such index (0 when none). index and bit are not
       touched. Returns start != 0 (the original's al, which its caller tests). */
    bool Init(uint32_t mask);

    /* 0x50BB70 (thiscall, no arguments; ret 0): Start. The index becomes the start index, and the bit becomes (1 << start) >> 1
       (the shift count is taken modulo 32, and the shift is signed). Returns the start index, which the original leaves in eax and its callers test. */
    int32_t Start();

    /* 0x50BB90 (thiscall, no arguments; ret 0): Advance. Moves the cursor to the next index below the limit whose bit is set in the
       mask (the bit moves up one per step). Returns the new index when one is found; otherwise the index and bit become 0 and the
       result is 0. */
    uint32_t Advance();
};

}

static_assert(sizeof(game::ai::CBitCursor) == 0x14, "CBitCursor is five dwords");

bool CC_THISCALL S4R_CBitCursor_Init(game::ai::CBitCursor *self, uint32_t mask); /* 0x50BB00 (thiscall, ret 4) */
int32_t CC_THISCALL S4R_CBitCursor_Start(game::ai::CBitCursor *self); /* 0x50BB70 (thiscall, ret 0) */
uint32_t CC_THISCALL S4R_CBitCursor_Advance(game::ai::CBitCursor *self); /* 0x50BB90 (thiscall, ret 0) */

#endif
