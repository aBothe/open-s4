/**
 * @file CStatistic_Count.cpp
 * @brief CStatistic (the statistics object at 0x795938)
 * @details
 *   `src/game/statistics/CStatistic_Count.cpp` (with `CStatistic.hpp`)
 *   `CStatistic::CountEvent` (0x4B9020): one event of a player and a kind: the pair's count (stride 0x44A, at +4), the player's total at +0x110 (stride 0x1128), and +0x224 (class 0) or +0x228 (others; the kinds 1, 6, 7 and 14 count only the total). The kind class is the byte table at 0x72E0B4. Checked: checkrets 0 mismatches (2118 hooks); romans1 seed trace identical with the counter skipped and on (7 of 7 in one run, 6 of 7 in another: a line missing from the harness run, no line differs). Called from 0x455860 (not yet rebuilt).
 */

/* game/statistics/CStatistic_Count.cpp - CStatistic::CountEvent (0x4B9020): one counted event of a player and a kind. */
#include "msvc6.h"
#include "game/statistics/CStatistic.hpp"
#include "game/objects/TypeByteTable.hpp"

namespace game::statistics {


/* 0x4B9020 (thiscall, two stack arguments; ret 8) */
void CStatistic::CountEvent(int player, int kind)
{
    /* the count of the pair (player, kind): index = kind + player * 0x44A, the table at +4 */
    int index = kind + player * 0x44A;
    *(int *)((char *)this + 4 + index * 4) += 1;

    /* the player's record: its total at +0x110 of the block (eventTotal), and the class counters (+0x224 and +0x228 of the block) */
    StatisticPlayerRecord &rec = players[player];
    rec.eventTotal += 1;

    switch (game::simulation::TypeByteTable::Entries()[kind]) {
    case 0:
        rec.settlerEventsClass0 += 1;
        return;
    case 1:
    case 6:
    case 7:
    case 0xE:
        break;
    default:
        rec.settlerEventsOther += 1;
        break;
    }
}

}

/* 0x4B90B0 (thiscall, two stack arguments; ret 8): the undo of CountEvent. The original's eax at the ret (the player's block) is
   not kept: its only caller, UncountSettler (0x4558A0), reads no value. Same index and class switch as CountEvent. */
void game::statistics::CStatistic::UncountEvent(int player, int kind)
{
    /* the pair's count, index kind + player * 0x44A, goes down when above zero */
    int32_t *pair = reinterpret_cast<int32_t *>(reinterpret_cast<char *>(this) + 4 + 4 * (kind + player * 0x44A));
    if (*pair > 0)
        *pair -= 1;

    /* the player's record: the total (+0x110 of the block) and the class counters go down when above zero; the compares are
       signed, as the original's, so the members (unsigned) are read through int32_t */
    StatisticPlayerRecord &rec = players[player];
    if (static_cast<int32_t>(rec.eventTotal) > 0)
        rec.eventTotal -= 1;

    switch (game::simulation::TypeByteTable::Entries()[kind]) {
    case 0: {
        if (static_cast<int32_t>(rec.settlerEventsClass0) > 0)
            rec.settlerEventsClass0 -= 1;
        return;
    }
    case 1:
    case 6:
    case 7:
    case 0xE:
        return;
    default: {
        if (static_cast<int32_t>(rec.settlerEventsOther) > 0)
            rec.settlerEventsOther -= 1;
        return;
    }
    }
}

void CC_THISCALL S4R_CStatistic_CountEvent(game::statistics::CStatistic *self, int player, int kind)
{
    self->CountEvent(player, kind);
}

void CC_THISCALL S4R_CStatistic_UncountEvent(game::statistics::CStatistic *self, int player, int kind)
{
    self->UncountEvent(player, kind);
    S4R_NO_TAIL_JUMP();
}
