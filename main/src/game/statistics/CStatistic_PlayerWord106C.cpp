/*
 * CStatistic_PlayerWord106C.cpp - CStatistic::PlayerWord106C (0x4BA280): the dword at +0x106C of the player's record
 */
#include "msvc6.h"
#include "game/statistics/CStatistic.hpp"

namespace game::statistics {

/* 0x4BA280 (thiscall, one stack argument: the player; ret 4): returns the dword at +0x106C of the player's record (records are
   0x1128 bytes apart). The original does no check of the player index, and neither does this. The name is a guess: the field's
   meaning is not known (PlayerMaxDisplayStrength reads the next dword, +0x1070). */
uint32_t CStatistic::PlayerWord106C(uint32_t player) const
{
    return players[player].playerWord106C;
}

}

/* hook entry point: thiscall, one stack argument (ret 4) */
uint32_t CC_THISCALL S4R_CStatistic_PlayerWord106C(game::statistics::CStatistic *self, uint32_t player)
{
    const uint32_t result = self->PlayerWord106C(player);
    S4R_NO_TAIL_JUMP();
    return result;
}
