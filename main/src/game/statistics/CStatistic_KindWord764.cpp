/*
 * CStatistic_KindWord764.cpp - CStatistic::AddToKindWord764 (0x4B94C0) and SubtractFromKindWord764 (0x4B9510)
 *
 * Both add (or subtract) the amount to the kindWord764 entry of the kind and to the entry of kind 83 of the same table (the
 * second counter), in that order. For kind 83 both are the same dword, so it changes twice, as the original does. Each returns
 * the address of the second counter in eax, which the original leaves there. No kind or player is checked.
 */

#include "msvc6.h"
#include "game/statistics/CStatistic.hpp"

namespace game::statistics {

namespace {

/* the entry of kindWord764 that the second counter is kept in (see StatisticPlayerRecord.hpp) */
constexpr uint32_t kSecondCounterKind = 83;

}

/* 0x4B94C0 (thiscall, three stack arguments: the player, the kind and the amount; ret 0xC; eax = the second counter) */
uint32_t *CStatistic::AddToKindWord764(uint32_t player, uint32_t kind, uint32_t amount)
{
    StatisticPlayerRecord &record = players[player];
    record.kindWord764[kind] += amount;
    uint32_t *const secondCounter = &record.kindWord764[kSecondCounterKind];
    *secondCounter += amount;
    return secondCounter;
}

/* 0x4B9510 (thiscall, three stack arguments: the player, the kind and the amount; ret 0xC; eax = the second counter) */
uint32_t *CStatistic::SubtractFromKindWord764(uint32_t player, uint32_t kind, uint32_t amount)
{
    StatisticPlayerRecord &record = players[player];
    record.kindWord764[kind] -= amount;
    uint32_t *const secondCounter = &record.kindWord764[kSecondCounterKind];
    *secondCounter -= amount;
    return secondCounter;
}

}

/* 0x4B94C0: thunk to CStatistic::AddToKindWord764 (thiscall, ret 0xC); returns the eax of the original */
uint32_t *CC_THISCALL S4R_CStatistic_AddToKindWord764(game::statistics::CStatistic *self, uint32_t player, uint32_t kind, uint32_t amount)
{
    uint32_t *const secondCounter = self->AddToKindWord764(player, kind, amount);
    S4R_NO_TAIL_JUMP();
    return secondCounter;
}

/* 0x4B9510: thunk to CStatistic::SubtractFromKindWord764 (thiscall, ret 0xC); returns the eax of the original */
uint32_t *CC_THISCALL S4R_CStatistic_SubtractFromKindWord764(game::statistics::CStatistic *self, uint32_t player, uint32_t kind, uint32_t amount)
{
    uint32_t *const secondCounter = self->SubtractFromKindWord764(player, kind, amount);
    S4R_NO_TAIL_JUMP();
    return secondCounter;
}
