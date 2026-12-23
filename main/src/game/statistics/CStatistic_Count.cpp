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

namespace game::statistics {

#define STAT_KIND_CLASS  ((uint8_t *)0x0072E0B4)   /* the class of each kind (a byte per kind) */

/* 0x4B9020 (thiscall, two stack arguments; ret 8) */
void CStatistic::CountEvent(int player, int kind)
{
    /* the count of the pair (player, kind): index = kind + player * 0x44A, the table at +4 */
    int index = kind + player * 0x44A;
    *(int *)((char *)this + 4 + index * 4) += 1;

    /* the player's block (stride 0x1128): its total at +0x110 */
    char *block = (char *)this + player * 0x1128;
    *(int *)(block + 0x110) += 1;

    switch (STAT_KIND_CLASS[kind]) {
    case 0:
        *(int *)(block + 0x224) += 1;
        return;
    case 1:
    case 6:
    case 7:
    case 0xE:
        break;
    default:
        *(int *)(block + 0x228) += 1;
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

    /* the player's block (stride 0x1128): the total at +0x110 goes down when above zero */
    char *block = reinterpret_cast<char *>(this) + player * 0x1128;
    int32_t *total = reinterpret_cast<int32_t *>(block + 0x110);
    if (*total > 0)
        *total -= 1;

    switch (STAT_KIND_CLASS[kind]) {
    case 0: {
        int32_t *classZero = reinterpret_cast<int32_t *>(block + 0x224);
        if (*classZero > 0)
            *classZero -= 1;
        return;
    }
    case 1:
    case 6:
    case 7:
    case 0xE:
        return;
    default: {
        int32_t *classOther = reinterpret_cast<int32_t *>(block + 0x228);
        if (*classOther > 0)
            *classOther -= 1;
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
