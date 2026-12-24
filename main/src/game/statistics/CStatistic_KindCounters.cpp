/**
 * @file CStatistic_KindCounters.cpp
 * @brief CStatistic: the four per-kind counters (0x4B9820, 0x4B98C0, 0x4B99A0, 0x4B9A40)
 * @details
 *   CStatistic::CountKindTable1 (0x4B9820), CountKindTable2 (0x4B98C0), CountKindTable3 (0x4B99A0) and CountKindTable4
 *   (0x4B9A40): four per-kind counters (thiscall, player and kind; ret 8). Each adds one to a dword of the player block
 *   (stride 0x1128, index kind + player * 0x44A) and one to the player total. Tables at block+0xC20, +0xD30, +0xE44,
 *   +0xF54 (67 kinds each); the names are by table offset because the game names are unknown. Only the first two check
 *   kind < 0x43 (nothing counted otherwise); the last two do not, as the original. Called from Kill (0x476070, not
 *   rebuilt yet) and other callers not yet read.
 *   Checked: checkrets, 0 mismatches; romans1 identical (6 of 6, hooks on against off); random-map runs through. The
 *   counters run only in some game events, so their values are not compared; verified by reading the disassembly.
 */

/* game/statistics/CStatistic_KindCounters.cpp - the four per-kind counters of CStatistic (see CStatistic.hpp). */
#include "msvc6.h"
#include "game/statistics/CStatistic.hpp"

namespace game::statistics {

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
    players[player].kindTable1[kind] += 1;
    players[player].kindTable1Total += 1;
}

/* 0x4B98C0 (thiscall, two stack arguments; ret 8): the kind table at +0xD30, total at +0xE3C; nothing for kind >= 0x43 */
void CStatistic::CountKindTable2(int player, int kind)
{
    if (kind >= 0x43)
        return;
    players[player].kindTable2[kind] += 1;
    players[player].kindTable2Total += 1;
}

/* 0x4B99A0 (thiscall, two stack arguments; ret 8): the kind table at +0xE44, total at +0xF50; no kind check */
void CStatistic::CountKindTable3(int player, int kind)
{
    CountInTable(this, player, kind, 0xE44, 0xF50); /* table left raw: no kind check, extent not known */
}

/* 0x4B9A40 (thiscall, two stack arguments; ret 8): the kind table at +0xF54, total at +0x1060; no kind check */
void CStatistic::CountKindTable4(int player, int kind)
{
    CountInTable(this, player, kind, 0xF54, 0x1060); /* table left raw: no kind check, extent not known */
}

}

/* 0x4B9420 (thiscall, three stack arguments; ret 0xC; eax = the address of the player's +0x760 dword). The kind table index is
   kind + 0x44A * player (dwords from +0x614), so the address is this + 0x614 + 0x1128 * player + 4 * kind. Both adds read and write
   the dword in turn, so for kind 83 the same dword gets the amount twice (the order of the original). No compare on the kind. */
uint32_t *game::statistics::CStatistic::AddToKindCounters(uint32_t player, uint32_t kind, int32_t amount)
{
    uint8_t *const base = reinterpret_cast<uint8_t *>(this);
    uint32_t *const kindSlot = reinterpret_cast<uint32_t *>(base + 0x614) + (kind + player * 0x44Au);
    *kindSlot = *kindSlot + static_cast<uint32_t>(amount);

    uint32_t *const word760 = &players[player].kindCounterTotal;
    *word760 = *word760 + static_cast<uint32_t>(amount);
    return word760;
}

uint32_t CC_THISCALL S4R_CStatistic_AddToKindCounters(game::statistics::CStatistic *self, uint32_t player, uint32_t kind, int32_t amount)
{
    uint32_t *const result = self->AddToKindCounters(player, kind, amount);
    S4R_NO_TAIL_JUMP();
    return reinterpret_cast<uintptr_t>(result);
}

void CC_THISCALL S4R_CStatistic_CountKindTable1(game::statistics::CStatistic *self, int player, int kind)
{
    self->CountKindTable1(player, kind);
}

void CC_THISCALL S4R_CStatistic_CountKindTable2(game::statistics::CStatistic *self, int player, int kind)
{
    self->CountKindTable2(player, kind);
}

void CC_THISCALL S4R_CStatistic_CountKindTable3(game::statistics::CStatistic *self, int player, int kind)
{
    self->CountKindTable3(player, kind);
}

void CC_THISCALL S4R_CStatistic_CountKindTable4(game::statistics::CStatistic *self, int player, int kind)
{
    self->CountKindTable4(player, kind);
}
