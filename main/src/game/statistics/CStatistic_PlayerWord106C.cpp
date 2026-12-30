/*
 * CStatistic_PlayerWord106C.cpp - CStatistic::PlayerWord106C (0x4BA280): the dword at +0x106C of the player's record
 */
#include "msvc6.h"
#include "game/statistics/CStatistic.hpp"

namespace game::statistics {

/* 0x4BA280 (thiscall, one stack argument: the player; ret 4): the dword at this + 0x106C + 0x1128 * player, which is +0x1068 of
   the player's record (the records start at this + 4). No check of the player index, as the original. Its only setter
   (0x4BA260) has no caller, so it reads 0 and the end statistic shows the game time instead. */
uint32_t CStatistic::PlayerWord106C(uint32_t player) const
{
    return players[player].word1068; /* this + 0x106C is +0x1068 of the record */
}

}

/* hook entry point: thiscall, one stack argument (ret 4) */
uint32_t CC_THISCALL S4R_CStatistic_PlayerWord106C(game::statistics::CStatistic *self, uint32_t player)
{
    const uint32_t result = self->PlayerWord106C(player);
    S4R_NO_TAIL_JUMP();
    return result;
}
