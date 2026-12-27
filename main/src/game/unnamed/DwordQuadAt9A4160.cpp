/* game/unnamed/DwordQuadAt9A4160.cpp - 0x523730, clears the four dwords of the static object at 0x9A4160 (see the header) */
#include "game/unnamed/DwordQuadAt9A4160.hpp"

namespace game::unnamed {

/* 0x523730 (thiscall, no arguments; ret 0) */
void DwordQuadAt9A4160::Clear()
{
    first = 0;
    second = 0;
    third = 0;
    fourth = 0;
}

} /* namespace game::unnamed */

/* 0x523730 (thiscall, no arguments; ret 0) */
void CC_THISCALL S4R_DwordQuadAt9A4160_Clear(game::unnamed::DwordQuadAt9A4160 *self)
{
    self->Clear();
    S4R_NO_TAIL_JUMP();
}
