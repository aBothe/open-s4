/**
 * @file CSettlerCensus.cpp
 * @brief CSettlerCensus (guess: the object that counts the settlers per player and kind; the lookup 0x4551D0 runs on it, its table at +0x988)
 * @details
 *   `src/game/CSettlerCensus.cpp` (with `CSettlerCensus.hpp`)
 *   `CSettlerCensus::CountSettler` (0x455860): the count of (player, kind) at +0x988 (index kind + player * 0x43), then `CStatistic::CountEvent` (0x4B9020). Checked: checkrets 0 mismatches (2119 hooks); romans1 seed trace identical with the counter skipped and on. Called from 0x4551D0 (not yet rebuilt) and from about 17 other callers.
 */

/* game/CSettlerCensus.cpp - CSettlerCensus::CountSettler (0x455860). */
#include "msvc6.h"
#include "game/CStatistic.hpp"
#include "game/CSettlerCensus.hpp"

namespace game::simulation {

/* 0x455860 (thiscall, two stack arguments; ret 8): the count of (player, kind) at +0x988 (index kind + player * 0x43), then
   the statistics object (0x795938) counts the same event */
void CSettlerCensus::CountSettler(int player, int kind)
{
    int *counts = (int *)((char *)this + 0x988);
    counts[kind + player * 0x43] += 1;
    CStatistic::Instance().CountEvent(player, kind);
}

}

void CC_THISCALL S4R_CSettlerCensus_CountSettler(game::simulation::CSettlerCensus *self, int player, int kind)
{
    self->CountSettler(player, kind);
}
