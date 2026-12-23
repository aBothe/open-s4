/**
 * @file CBitCursor.cpp
 * @brief CBitCursor (CBitCursor.hpp): the bit cursor used by the iterator at 0x50C330.
 */
#include "s4.h"
#include "game/ai/CBitCursor.hpp"

namespace game::ai {

/* 0x50BB70 (thiscall, no arguments; ret 0): Start. */
int32_t CBitCursor::Start()
{
    index = start;
    bit = static_cast<uint32_t>(static_cast<int32_t>(1u << (static_cast<uint32_t>(start) & 31u)) >> 1);
    return start;
}

/* 0x50BB90 (thiscall, no arguments; ret 0): Advance. The loop shifts the bit up and steps the index while the index is below the
   limit, and stops at the first position whose bit is set in the mask. On failure both the index and the bit are cleared. */
uint32_t CBitCursor::Advance()
{
    int32_t i = index;
    uint32_t b = bit;
    if (i < limit) {
        do {
            b <<= 1;
            ++i;
            if (b & mask) {
                index = i;
                bit = b;
                return static_cast<uint32_t>(i);
            }
        } while (i < limit);
    }
    index = 0;
    bit = 0;
    return 0;
}

} /* namespace game::ai */

int32_t CC_THISCALL S4R_CBitCursor_Start(game::ai::CBitCursor *self)
{
    const int32_t result = self->Start();
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_CBitCursor_Advance(game::ai::CBitCursor *self)
{
    const uint32_t result = self->Advance();
    S4R_NO_TAIL_JUMP();
    return result;
}
