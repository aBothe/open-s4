/**
 * @file CStatistic_KindCounters.cpp
 * @brief CStatistic: the four per-kind counters (0x4B9820, 0x4B98C0, 0x4B99A0, 0x4B9A40)
 * @details
 *   Each takes (player, kind) with ret 8 and counts the event in one of four per-player tables. The index is
 *   kind + player * 0x44A (dwords), so each player's block has stride 0x1128. Each table holds 67 dwords (0x43
 *   kinds); the total of the table is the dword after it. Only 0x4B9820 and 0x4B98C0 check kind < 0x43 (a
 *   signed compare: nothing is counted for a larger kind); 0x4B99A0 and 0x4B9A40 do not check it, so a kind of 67
 *   or more writes into the next region. That is the original's behaviour and is kept.
 */

/* game/CStatistic_KindCounters.cpp - the four per-kind counters of CStatistic (see CStatistic.hpp). */
#include "msvc6.h"
#include "game/CStatistic.hpp"

namespace game::simulation {

namespace {

/* the count of one kind in the player's table at block + table, and the player's total at block + total */
inline void CountInTable(CStatistic *self, int player, int kind, int table, int total)
{
    char *block = (char *)self + player * 0x1128;
    *(int *)(block + table + kind * 4) += 1;
    *(int *)(block + total) += 1;
}

}

/* 0x4B9820 (thiscall, two stack arguments; ret 8): the kind table at +0xC20, total at +0xD2C; nothing for kind >= 0x43 */
void CStatistic::CountKindTable1(int player, int kind)
{
    if (kind >= 0x43)
        return;
    CountInTable(this, player, kind, 0xC20, 0xD2C);
}

/* 0x4B98C0 (thiscall, two stack arguments; ret 8): the kind table at +0xD30, total at +0xE3C; nothing for kind >= 0x43 */
void CStatistic::CountKindTable2(int player, int kind)
{
    if (kind >= 0x43)
        return;
    CountInTable(this, player, kind, 0xD30, 0xE3C);
}

/* 0x4B99A0 (thiscall, two stack arguments; ret 8): the kind table at +0xE44, total at +0xF50; no kind check */
void CStatistic::CountKindTable3(int player, int kind)
{
    CountInTable(this, player, kind, 0xE44, 0xF50);
}

/* 0x4B9A40 (thiscall, two stack arguments; ret 8): the kind table at +0xF54, total at +0x1060; no kind check */
void CStatistic::CountKindTable4(int player, int kind)
{
    CountInTable(this, player, kind, 0xF54, 0x1060);
}

}

void CC_THISCALL S4R_CStatistic_CountKindTable1(game::simulation::CStatistic *self, int player, int kind)
{
    self->CountKindTable1(player, kind);
}

void CC_THISCALL S4R_CStatistic_CountKindTable2(game::simulation::CStatistic *self, int player, int kind)
{
    self->CountKindTable2(player, kind);
}

void CC_THISCALL S4R_CStatistic_CountKindTable3(game::simulation::CStatistic *self, int player, int kind)
{
    self->CountKindTable3(player, kind);
}

void CC_THISCALL S4R_CStatistic_CountKindTable4(game::simulation::CStatistic *self, int player, int kind)
{
    self->CountKindTable4(player, kind);
}
