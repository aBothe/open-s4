/*
 * CStatistic_KindCountAt22C.cpp - CStatistic::KindCountAt22C (0x4B93A0): the player's count of a kind in the +0x22C table
 */
#include "msvc6.h"
#include "game/statistics/CStatistic.hpp"

namespace game::statistics {

/* 0x4B93A0 (thiscall, player and kind on the stack; ret 8): returns the dword at +0x22C + 4 * (kind + 1098 * player). The
   original does no check of the arguments and reads the table for any player and kind, and so does this. Names are by table
   offset (the game's names are unknown). RemoveOfKind takes its amounts from this table. */
uint32_t CStatistic::KindCountAt22C(uint32_t player, uint32_t kind)
{
    const uint8_t *const self = reinterpret_cast<const uint8_t *>(this);
    return *reinterpret_cast<const uint32_t *>(self + 0x22Cu + 4u * (kind + 1098u * player));
}

}

/* hook entry point: thiscall, two stack arguments (ret 8) */
uint32_t CC_THISCALL S4R_CStatistic_KindCountAt22C(game::statistics::CStatistic *self, uint32_t player, uint32_t kind)
{
    return self->KindCountAt22C(player, kind);
}
