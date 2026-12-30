/* game/unnamed/DwordQuadAt9A4160.hpp - four dwords of the static object at 0x9A4160 (no class name is known; the name is its
   address). The constructor 0x523730 clears them; it is reached through the static wrapper at 0x523780 (loads ECX). */
#ifndef S4R_GAME_UNNAMED_DWORDQUADAT9A4160_HPP
#define S4R_GAME_UNNAMED_DWORDQUADAT9A4160_HPP

#include "msvc6.h"

namespace game::unnamed {

struct DwordQuadAt9A4160 {
    uint32_t first;
    uint32_t second;
    uint32_t third;
    uint32_t fourth;

    /* the game's one object (0x9A4160 in the exe) */
    static DwordQuadAt9A4160 &Instance() { static DwordQuadAt9A4160 value; return value; }

    /* 0x523730 (thiscall, no arguments; ret 0): clears the four dwords */
    void Clear();
};

static_assert(sizeof(DwordQuadAt9A4160) == 0x10, "four dwords");

} /* namespace game::unnamed */

/* hook thunk of DwordQuadAt9A4160::Clear (0x523730) */
void CC_THISCALL S4R_DwordQuadAt9A4160_Clear(game::unnamed::DwordQuadAt9A4160 *self);

#endif
