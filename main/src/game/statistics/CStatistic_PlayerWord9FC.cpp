/*
 * CStatistic_PlayerWord9FC.cpp - CStatistic::AddToPlayerWord9FC (0x4B95E0): adds an amount to the player's playerWord9FC
 */
#include "msvc6.h"
#include "game/statistics/CStatistic.hpp"

namespace game::statistics {

/* 0x4B95E0 (thiscall, two stack arguments: the player and the amount; ret 8). The original adds the amount to the dword at
   this + 0x1128 * player + 0xA00 (the record's playerWord9FC) and leaves its address in eax; the caller of this one is not known. */
uint32_t *CStatistic::AddToPlayerWord9FC(uint32_t player, uint32_t amount)
{
    StatisticPlayerRecord &record = players[player];
    record.playerWord9FC += amount;
    return &record.playerWord9FC;
}

}

/* 0x4B95E0: thunk to CStatistic::AddToPlayerWord9FC (thiscall, ret 8); returns the eax of the original */
uint32_t *CC_THISCALL S4R_CStatistic_AddToPlayerWord9FC(game::statistics::CStatistic *self, uint32_t player, uint32_t amount)
{
    uint32_t *const word = self->AddToPlayerWord9FC(player, amount);
    S4R_NO_TAIL_JUMP();
    return word;
}
