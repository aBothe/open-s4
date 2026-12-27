/* game/ai/TallyCounts.hpp - eight signed counts with two flag dwords and a counter (the owner class is not identified; no
   caller or vtable of the three functions was found, so the names are guesses from their use).
   0x50DEB0 (Score), 0x50DEF0 (Add) and 0x50DF40 (Covers). The layout is what these functions read; +0x20..+0x3F is not read. */
#ifndef S4R_GAME_AI_TALLYCOUNTS_HPP
#define S4R_GAME_AI_TALLYCOUNTS_HPP

#include "msvc6.h"
#include "game/ai/TallyContribution.hpp"

namespace game::ai {

struct TallyCounts {
    /* 0x50DEB0 (thiscall, no argument; ret 0; returns eax): for each count above 0, the truncated square root of the count
     * plus 100, summed; then 10 times the counter (+0x48). 32-bit wrapping, as the original's lea arithmetic. */
    int32_t Score() const;

    /* 0x50DEF0 (thiscall, one stack argument: the contribution; ret 4; returns eax = this): each count gets the contribution's
     * unsigned 16-bit count of the same index, the contribution's flagsA and flagsB are ORed into flagsA and flagsB, and the
     * counter is incremented. */
    TallyCounts *Add(const TallyContribution *contribution);

    /* 0x50DF40 (thiscall, one stack argument: the required counts; ret 4; returns al): true when every count here is at least
     * the required one (signed), the counter is at least the required counter (signed), and every bit of the required flags is
     * set here. The original's eax is not 0 on the false path (it is a pointer); only al is defined. */
    bool Covers(const TallyCounts *required) const;

    int32_t  counts[8];   /* +0x00..+0x1C: signed */
    uint8_t  notRead[0x20]; /* +0x20..+0x3F: not read by these functions */
    uint32_t flagsA;      /* +0x40 */
    uint32_t flagsB;      /* +0x44 */
    int32_t  count;       /* +0x48: the counter */
};

static_assert(offsetof(TallyCounts, counts) == 0x00, "TallyCounts::counts");
static_assert(offsetof(TallyCounts, flagsA) == 0x40, "TallyCounts::flagsA");
static_assert(offsetof(TallyCounts, flagsB) == 0x44, "TallyCounts::flagsB");
static_assert(offsetof(TallyCounts, count) == 0x48, "TallyCounts::count");

} /* namespace game::ai */

/* hook entry points (thiscall; the stack arguments of each function) */
int32_t CC_THISCALL S4R_TallyCounts_Score(game::ai::TallyCounts *self);
game::ai::TallyCounts *CC_THISCALL S4R_TallyCounts_Add(game::ai::TallyCounts *self, game::ai::TallyContribution *contribution);
uint8_t CC_THISCALL S4R_TallyCounts_Covers(game::ai::TallyCounts *self, game::ai::TallyCounts *required);

#endif
