/*
 * CStatistic_KindWord764PlusCountAt22C.cpp - CStatistic::KindWord764PlusCountAt22C (0x4B93D0): the sum of the player's kind word
 * (PlayerKindWord764, 0x4B9560) and the player's count of the kind (KindCountAt22C, 0x4B93A0)
 */
#include "msvc6.h"
#include "game/statistics/CStatistic.hpp"

namespace game::statistics {

/* 0x4B93D0 (thiscall, two stack arguments: player and kind; ret 8; returns the sum in eax). The original reads both values
   for any player and kind, with no check, and so does this. */
uint32_t CStatistic::KindWord764PlusCountAt22C(uint32_t player, uint32_t kind)
{
    const uint32_t kindWord = PlayerKindWord764(player, kind);
    return kindWord + KindCountAt22C(player, kind);
}

}

/* 0x4B93D0: thunk to CStatistic::KindWord764PlusCountAt22C (thiscall, ret 8) */
uint32_t CC_THISCALL S4R_CStatistic_KindWord764PlusCountAt22C(game::statistics::CStatistic *self, uint32_t player, uint32_t kind)
{
    return self->KindWord764PlusCountAt22C(player, kind);
}
