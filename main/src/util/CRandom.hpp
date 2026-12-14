/* util/CRandom.hpp - the game's random generator state: two dwords, the seed and the number of draws (no class name of its
   own in the original: a guess, named after its job; CGameType holds one at +0x2C). */
#ifndef S4R_UTIL_CRANDOM_HPP
#define S4R_UTIL_CRANDOM_HPP

#include "msvc6.h"

namespace util {

struct CRandom {
    uint32_t seed;      /* +0x00 */
    uint32_t counter;   /* +0x04: the number of draws */

    /* one step: the counter goes up, the seed becomes seed * 0x6C078965 + 1; returns the whole new seed (the original's
       inlined form) */
    uint32_t Step()
    {
        ++counter;
        seed = seed * 0x6C078965u + 1;
        return seed;
    }

    /* 0x4533C0 (thiscall, no arguments; ret 0): one step; returns the upper 16 bits of the new seed */
    uint32_t Next();
};

static_assert(sizeof(CRandom) == 8, "seed and counter");

}

/* the hook entry (thiscall, no arguments) */
uint32_t CC_THISCALL S4R_CRandom_Next(util::CRandom *self);

#endif
