/**
 * @file CBitCursor.cpp
 * @brief CBitCursor (CBitCursor.hpp): the bit cursor used by the iterator at 0x50C330.
 */
#include "msvc6.h"
#include "game/ai/CBitCursor.hpp"

namespace game::ai {

/* 0x50BB00 (thiscall, one stack argument: the mask; ret 4): Init. The lowest set bit among the indices 1..8 gives start, the highest
   among 8..1 gives limit; both stay 0 when no bit is set. */
bool CBitCursor::Init(uint32_t m)
{
    mask = m;
    start = 0;
    limit = 0;
    uint32_t low = 1;
    for (int32_t i = 1; i <= 8; ++i, low <<= 1) {
        if (m & low) {
            start = i;
            break;
        }
    }
    uint32_t high = 0x80;
    for (int32_t i = 8; i >= 1; --i, high >>= 1) {
        if (m & high) {
            limit = i;
            break;
        }
    }
    return start != 0;
}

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

bool CC_THISCALL S4R_CBitCursor_Init(game::ai::CBitCursor *self, uint32_t mask)
{
    const bool result = self->Init(mask);
    S4R_NO_TAIL_JUMP();
    return result;
}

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
