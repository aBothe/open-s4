/* game/statistics/CStatistic.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSTATISTIC_HPP
#define S4R_CSTATISTIC_HPP

#include "config/ConfigVariables.hpp"
#include "msvc6.h"
#include "game/statistics/StatisticPlayerRecord.hpp"

/* CStatistic.cpp */

/* CStatistic (RTTI name CStatistic): the statistics of the running game, one at 0x795938 in the exe. 0x9A70 bytes:
   the vptr, 0x269A dwords of values and one more dword. Its per-tick update (S4R_Statistic_*) is in game::statistics::CStatistic.cpp.
   Virtual slots in this order: 0 Load and 1 Save (stdcall, the object as the first stack argument, which the savegame's
   generic writer and reader call through the slots), 2 PlayerWordBC8 (thiscall). CEndStatistic derives from it. */
namespace game::statistics {
struct CStatistic {
    static CStatistic &Instance() { return *reinterpret_cast<CStatistic *>(s_storage); }
    /* 0x795938 in the exe: the rebuild's own storage, constructed by the start-up code through Construct() */
    alignas(8) static uint8_t s_storage[0x9A70];
    /* the constructor zeroes the values (Reset) */
    CStatistic();
    virtual void __attribute__((stdcall)) Load(void *stream); /* slot 0, 0x4B8D60: ret 8 */
    virtual void __attribute__((stdcall)) Save(void *stream); /* slot 1, 0x4B8DE0: ret 8 */
    /* 0x7964F8: per player record a pair of dwords, the damage scale for the own team and (+4) for other teams; byteOffset is
       8 * slot or the player's record offset, as the callers compute it */
    static const uint32_t &DamageScaleAt(uint32_t byteOffset)
    {
        return *reinterpret_cast<const uint32_t *>(reinterpret_cast<const uint8_t *>(s_storage) + 0xBC0 + byteOffset);
    }
    /* the two dwords of DamageScaleAt by player: the player's displayStrength and fightingStrength */
    uint32_t DamageScale(uint32_t player, bool otherTeam) const
    {
        return otherTeam ? players[player].fightingStrength : players[player].displayStrength;
    }
    /* 1 once the start values are copied (CopyStartValues, 0x79F3C4). The snapshot step of the update uses the same byte. */
    static uint8_t &StartValuesCopiedFlag() { static uint8_t value{}; return value; }
    /* the int at 0x795770: the amount of AddClampedAmount, clamped to 1..99 */
    static int32_t &ClampedAmount() { return ::config::ConfigVariables::Value(::config::ConfigVariable::MAGIC_ManaPerDonation); }
    /* the int at 0x795058: the amount of AddClampedAmountB, clamped to 0..999 (its name is not known) */
    static int32_t &ClampedAddendB() { return ::config::ConfigVariables::Value(::config::ConfigVariable::MAGIC_ManaPerBigTemple); }
    /* the int at 0x7955D0: the amount of SubtractClampedAmount, clamped to 1..999 (its name is not known) */
    static int32_t &ClampedSubtrahend() { return ::config::ConfigVariables::Value(::config::ConfigVariable::MAGIC_VikingWarmachineShotCost); }
    /* the divisor of the statistic (1000 when not positive) (0x79F3B0) */
    static int &StatDivisor() { return ::config::ConfigVariables::Value(::config::ConfigVariable::LOGIC_FightingStrengthDivisor); }
    /* +0x04: the player records, players[p] at +4 + 0x1128 * p (players[0] unused); the layout is in StatisticPlayerRecord.hpp */
    StatisticPlayerRecord players[9];
    int32_t              tail;    /* +0x9A6C: kept apart from the values */

    /* 0x4b8d00 (thiscall, no argument; ret 0; returns this): placement-new of the object at this, the start-up code's call */
    CStatistic *Construct();
    void        Reset();     /* 0x4b8d20: all values 0 */
    /* 0x4B9630 (thiscall, two stack arguments: the player and the amount; ret 8): adds the amount to the dword at +0xA04 of the
       player's record (records are 0x1128 bytes apart). The field's name is not known: dummy name. */
    void        AddToRecordA04(int player, int amount);
    void        Assign(CStatistic *src); /* 0x4ba180: updates src first, then copies it */
    void        CopyStartValues();       /* 0x4ba860: once per run: the block at +0xA08 of each of the 9 player records (stride 0x1128) to +0x107C */
    /* 0x4ba7a0 (thiscall, no argument; ret 0): for players 1..8, copies four tables of the record to their next table and adds
       the copied values to the total that follows (the totals are not reset). The loop is in the .cpp. */
    void        CopyPlayerTables();
    void        Add(int player, int kind, int amount);      /* 0x4b8e30 (ret 0xC): adds the amount to the player's count of the kind */
    void        Subtract(int player, int kind, int amount);
    /* 0x4B8F00 (thiscall, two stack arguments: the player and the kind; ret 8): the player's count of the kind, the dword at
       +0xA08 + 4 * kind of the player's block (stride 0x1128). */
    uint32_t    KindCount(uint32_t player, uint32_t kind);
    /* 0x4B8F30 (thiscall, two stack arguments: the player and the kind; ret 8): the start value of the player's kind, the dword at
       +0x107C + 4 * kind of the player's block (stride 0x1128), the copy that CopyStartValues makes of +0xA08. */
    uint32_t    StartKindCount(uint32_t player, uint32_t kind);
    /* 0x4B9FC0 (thiscall, four stack arguments: the player, the race, the kind and the amount; ret 0x10): adds the amount, times the
       signed bytes +2, +3 and +4 of the building-type record (0x68CFB0 + 848 * (kind + 83 * race)), to the player's sums through
       AddToPlayerSums (0x4B9C50), with the flag for kinds 0x40..0x4B. Returns the eax the original leaves (see the .cpp). */
    uint32_t    AddWeightedAmount(uint32_t player, uint32_t race, uint32_t kind, int32_t amount);
    /* 0x4B9C50 (thiscall on the player's block rec = this + 4 + 0x1128 * player, five stack arguments: the player, w3, w2, w4 and
       the flag; ret 0x14): adds w3, w2 and w4 to the block's sums (+0xBA4, +0xBA8, +0xBAC, and their total to +0xBC4), and to
       +0xBB0, +0xBB4 and +0xBB8 when the flag byte is set; then S4R_PlayerStat_Update runs for the player. Returns the dword at
       +0x1074 as it was before that update, which is the eax the original leaves. Static: it takes the block, not CStatistic. */
    static uint32_t AddToPlayerSums(StatisticPlayerRecord &record, uint32_t player, uint32_t w3, uint32_t w2, uint32_t w4, uint32_t flag);
    /* 0x4B9330 (thiscall, three stack arguments; ret 0xC): takes the amount off the player's count of the kind (+0x22C) and off the
       total at +0x610, with no clamp, then calls AddWeightedAmount (0x4B9FC0) with the player's race and the negated amount. */
    void        RemoveOfKind(int player, int kind, int amount); /* 0x4b8ea0 (ret 0xC): takes up to the amount off the player's count of the kind */
    /* 0x4B93A0 (thiscall, two stack arguments: player and kind; ret 8): returns the dword at +0x22C + 4 * (kind + 1098 * player),
       the player's count of the kind that RemoveOfKind takes from. Names are by table offset. */
    uint32_t    KindCountAt22C(uint32_t player, uint32_t kind);
    /* 0x4B93D0 (thiscall, two stack arguments: player and kind; ret 8): the player's kind word of PlayerKindWord764 plus the
       player's count of KindCountAt22C; returns the sum (the original calls both in this order and adds the results). */
    uint32_t    KindWord764PlusCountAt22C(uint32_t player, uint32_t kind);
    /* 0x4B95E0 (thiscall, two stack arguments: the player and the amount; ret 8): adds the amount to playerWord9FC of the player's
       record and returns the address of that dword (the original leaves it in eax). */
    uint32_t   *AddToPlayerWord9FC(uint32_t player, uint32_t amount);
    /* 0x4B9020 (thiscall, two stack arguments: the player and the kind; ret 8): counts one event of the player and kind:
       the count of the (player, kind) pair (stride 0x44A, at +4), the player's total at +0x110 of the block (stride 0x1128),
       and +0x224 for kind class 0 or +0x228 for the other classes (kinds of class 1, 6, 7 and 14 count only the total). */
    void        CountEvent(int player, int kind);
    /* 0x4B90B0 (thiscall, two stack arguments: the player and the kind; ret 8; the undo of CountEvent): the pair's count goes down
       when above zero, the player's total at +0x110 too, then +0x224 or +0x228 by the kind class (the same switch as CountEvent,
       read from the byte table at 0x72E0B4; class 0 takes +0x224, classes 1, 6, 7 and 14 nothing, the others and any class above
       14 take +0x228). The original's eax at the ret is the player's block; the only caller (UncountSettler, 0x4558A0) reads no value. */
    void        UncountEvent(int player, int kind);
    /* The four per-kind counters. Each player's block (stride 0x1128) holds a dword per kind (67 kinds, index
       kind + player * 0x44A) at a table offset and a total dword after it. Names are by table offset (the game's
       own names are unknown). */
    void        CountKindTable1(int player, int kind); /* 0x4B9820 (ret 8): table at block+0xC20, total +0xD2C; kind < 0x43 only */
    void        CountKindTable2(int player, int kind); /* 0x4B98C0 (ret 8): table at block+0xD30, total +0xE3C; kind < 0x43 only */
    void        CountKindTable3(int player, int kind); /* 0x4B99A0 (ret 8): table at block+0xE44, total +0xF50; no kind check */
    void        CountKindTable4(int player, int kind); /* 0x4B9A40 (ret 8): table at block+0xF54, total +0x1060; no kind check */
    /* 0x4B9420 (thiscall, three stack arguments: the player, the kind and the amount; ret 0xC; returns eax = the address of the
       player's +0x760 dword, the counter of the second add): adds the amount to the kind table of the player (dword at block+0x614 +
       4 * kind, the kind index is kind + 0x44A * player) and then to the dword at block+0x760 (block = this + 0x1128 * player). For
       kind 83 (0x53) the two are the same dword, so it gets the amount twice, as the original. The name is a guess. */
    uint32_t   *AddToKindCounters(uint32_t player, uint32_t kind, int32_t amount);
    /* 0x4B7760 (cdecl, two arguments: the player, the amount; ret 0): adds the amount to the mana of player p,
       the value S4R_PlayerMana reads: the record at 0x7D1B68 + 0x90 * p, its word at +0 gets bit 0 set and its word at +4
       is an EncodedMana. Players outside 1..count do nothing. Static: it does not use this. */
    static uint32_t AddMana(uint32_t player, uint32_t amount);
    /* 0x4B77A0 (cdecl, two arguments: the player, the amount; ret 0): takes the amount off the mana of player p,
       clamped at 0 (the decoded value below the amount becomes 0). The record and the flag are those of AddMana: the word
       at +0 gets bit 0 set, the value at +4 is an EncodedMana. Players outside 1..count do nothing. Static. */
    static uint32_t SubtractMana(uint32_t player, uint32_t amount);
    /* 0x4B7500 (cdecl, one argument: the player; ret 0): SubtractMana of the player by the global int at 0x7955D0 clamped to
       1..999 (signed compares). The return value is the eax that 0x4B77A0 leaves: the player when it is outside 1..count, else the
       record address 0x7D1B68 + 0x90 * p. The name is a guess (the global is not named). Static. */
    static uint32_t SubtractClampedAmount(uint32_t player);
    /* 0x4B7430 (cdecl, one argument; ret 0): adds the global amount (the int at 0x795770, clamped to 1..99) to the player's
       mana (AddMana) and to the second (the word at +8 of the same record, XOR 0x17A65B3C). Static. */
    static void AddClampedAmount(uint32_t player);
    /* 0x4B7480 (cdecl, one argument: the player; ret 0): the global int at 0x795058 clamped to 0..999 (signed compares; its name is
       not known) is added to the player's mana (AddMana, which checks the player), then to the word at +8 of the
       record (XOR 0x17A65B3C coded; no range check on the player, as the original). Returns the eax the original leaves: the record
       address 0x7D1B68 + 0x90 * p (recomputed after the calls). Static. */
    static uint32_t AddClampedAmountB(uint32_t player);
    /* 0x4B7800 (cdecl, two arguments: the player and the value; ret 0): takes the value off the mana of player p when
       the decoded value is at least the value (unsigned compare). The word at +0 of the record gets bit 0 set and the value is
       coded again. Returns the whole eax the original leaves: the player with the low byte cleared when the player is outside
       1..count; else the record address with the low byte cleared, and with the low byte 1 when the value was taken. Static. */
    static uint32_t TrySubtractMana(uint32_t player, uint32_t value);
    /* 0x4B7310 (cdecl, two arguments: the player and the slot; ret 0): the coded word of the slot of the player's record (+0x10 + 4 *
       slot, XOR (-1 - slot) * 0x6CB89CBB), returned when it is at least 1, else 1. Outside 1..NumPlayers or slot 8 and up: 1. Static. */
    static int32_t SlotWordOrOne(uint32_t player, uint32_t slot);
    /* 0x4B7540 (cdecl, three arguments: the player, the slot and the flags; ret 0): a count of 0..99 from the slot's coded word and the
       player's mana (see the .cpp). 0 for a bad player, race or slot; 99 when flags bit 0 is set. Static. */
    static int32_t SlotCount(uint32_t player, uint32_t slot, uint32_t flags);
    /* 0x4B9610 (thiscall, one stack argument: the player; ret 4): the dword at +8 of the player's block (stride 0x1128).
       The name is a guess: the field's meaning is not known. */
    uint32_t    PlayerWord8(uint32_t player);

    /* 0x4B9BB0 (thiscall, one stack argument: the player; ret 4; virtual slot 2): the dword at +0xBC8 of the player's block
       (stride 0x1128). The name is a guess: the field's meaning is not known. */
    virtual uint32_t PlayerWordBC8(uint32_t player);

    /* 0x4B9220 (thiscall, one stack argument: the player; ret 4): the dword at +0x220 of the player's block
       (stride 0x1128). The name is a guess: the field's meaning is not known. */
    uint32_t    PlayerWord220(uint32_t player);
    /* 0x4B91A0 (thiscall, two stack arguments: the player and the slot; ret 8): counts one event of the slot: the player's kind
       table (dword at +0x114 + 4 * slot) and its total (+0x220) go up. */
    void        CountPlayerSlot(uint32_t player, uint32_t slot);
    /* 0x4B8F80 (thiscall, three stack arguments: the player, the slot and the amount; ret 0xC): adds the amount to the player's
       second slot table (+0xAB8, index = slot) and to the dword at +0xB64 of the player's block (the name of +0xB64 is not known). */
    void        AddToSlot(uint32_t player, uint32_t slot, uint32_t amount);
    /* 0x4B9780 (thiscall, three stack arguments: the player, the slot and the amount; ret 0xC): adds the amount to the player's
       third slot table (+0xB84, index = slot) and to the dword at +0xB9C of the block (both names not known). */
    void        AddToSlotTable3(uint32_t player, uint32_t slot, uint32_t amount);

    /* 0x4B9240 (thiscall, one stack argument: the player; ret 4): the dword at +0x224 of the player's block
       (stride 0x1128). CountEvent (0x4B9020) adds one here for a settler event of kind class 0 (the total is +0x110). */
    uint32_t    PlayerSettlerEventsClass0(uint32_t player);

    /* 0x4B92A0 (thiscall, one stack argument: the player; ret 4): the dword at +0x228 of the player's block
       (stride 0x1128). CountEvent adds one here for a settler event of the other kind classes; the classes 1, 6, 7 and 14 count only the total. */
    uint32_t    PlayerSettlerEventsOther(uint32_t player);

    /* 0x4B94A0 (thiscall, one stack argument: the player; ret 4): the dword at +0x760 of the player's block
       (stride 0x1128). The name is a guess: the field's meaning is not known. */
    uint32_t    PlayerWord760(uint32_t player);

    /* 0x4B98A0 (thiscall, one stack argument: the player; ret 4): the total of table 1 (+0xD2C of the player's block).
       Table 1 (CountKindTable1, +0xC20) counts the kills of kind 1 by the attacker, per object type (CMapObjectMgr_Kill.cpp). */
    uint32_t    PlayerKind1ByAttackerTotal(uint32_t player);

    /* 0x4B9940 (thiscall, one stack argument: the player; ret 4): the total of table 2 (+0xE3C of the player's block).
       Table 2 (CountKindTable2, +0xD30) counts the kills of kind 1 by the owner of the object (the owner nibble), per object type. */
    uint32_t    PlayerKind1ByOwnerTotal(uint32_t player);

    /* 0x4B9980 (thiscall, one stack argument: the player; ret 4): the dword at +0xE40 of the player's block
       (stride 0x1128). The name is a guess: the field's meaning is not known. */
    uint32_t    PlayerWordE40(uint32_t player);
    /* 0x4B9960 (thiscall, one stack argument: the player; ret 4; no result in eax that a caller reads): adds one to the dword at
       +0xE40 of the player's block (stride 0x1128). The counterpart of PlayerWordE40. */
    void        IncrementPlayerWordE40(uint32_t player);
    /* 0x4BA2A0 (thiscall, three stack arguments: first, second and kind; ret 0xC): adds one to the dword at +0x378 + 4 * kind of the
       block of `first` and to the dword at +0x4C4 + 4 * kind of the block of `second` (the kind index is 1098 dwords per player,
       the block stride 0x1128). The original leaves the address of the second counter in eax; the only caller overwrites eax
       before reading it. */
    void        CountPlayerKindPair(uint32_t first, uint32_t second, uint32_t kind);
    /* 0x4B9680 (thiscall, three stack arguments: player, kind and amount; ret 0xC): adds the amount to the dword at +0xB68 + 4 * (kind
       + 1098 * player) and to the dword at +0xB80 of the player's block (stride 0x1128). Names are dummies (table at +0xB68, total
       at +0xB80). Returns the address of the +0xB80 dword, the eax the original leaves. */
    uint32_t   *AddToTableB68AndB80(uint32_t player, uint32_t kind, uint32_t amount);
    /* 0x4BA300 (thiscall, one stack argument: the player; ret 4): the sum of the dwords +0x430, +0x434 and +0x438 of the player's block
       (stride 0x1128). Field names are unknown. */
    uint32_t    PlayerSumAt430(uint32_t player);
    /* 0x4BA330 (thiscall, one stack argument: the player; ret 4): the sum of the dwords +0x57C, +0x580 and +0x584 of the player's block
       (stride 0x1128). Field names are unknown. */
    uint32_t    PlayerSumAt57C(uint32_t player);

    /* 0x4B9A20 (thiscall, one stack argument: the player; ret 4): the total of table 3 (+0xF50 of the player's block).
       Table 3 (CountKindTable3, +0xE44) counts the kills of kinds 2 and 4 by the attacker, per object type. */
    uint32_t    PlayerKind24ByAttackerTotal(uint32_t player);

    /* 0x4B9AC0 (thiscall, one stack argument: the player; ret 4): the total of table 4 (+0x1060 of the player's block).
       Table 4 (CountKindTable4, +0xF54) counts the kills of kinds 2 and 4 by the owner of the object, per object type. */
    uint32_t    PlayerKind24ByOwnerTotal(uint32_t player);

    /* 0x4B9B00 (thiscall, one stack argument: the player; ret 4): the strength base (+0xBA0 of the player's block).
       SetFightingStrength raises the new strength to this value when it is below it (the name is a guess). */
    uint32_t    PlayerStrengthBase(uint32_t player);
    /* 0x4B9B40 (thiscall, one stack argument: the player; ret 4): the land update (S4R_Statistic_UpdateLand) first, then
       PlayerStrengthBase. The name is a guess. CStatisticArchive::ArchiveStrengthBase reads it. */
    uint32_t    PlayerStrengthBaseAfterLand(uint32_t player);

    /* 0x4B9B20 (thiscall, one stack argument: the player; ret 4): a maximum kept by the statistics update (+0x1070 of the
       player's block; the name is a guess). */
    uint32_t    PlayerMaxDisplayStrength(uint32_t player);

    /* 0x4B9B90 (thiscall, one stack argument: the player; ret 4): the dword at +0x1068 of the player's block
       (stride 0x1128). The name is a guess: the field's meaning is not known. */
    uint32_t    PlayerWord1068(uint32_t player);

    /* 0x4BA280 (thiscall, one stack argument: the player; ret 4): the dword at +0x106C of the player's block (stride 0x1128).
       The name is a guess: the field's meaning is not known. */
    uint32_t    PlayerWord106C(uint32_t player) const;

    /* 0x4B9B70 (thiscall, one stack argument: the player; ret 4): the dword at +0x1064 of the player's block (stride 0x1128).
       The name is a guess: the field's meaning is not known. */
    uint32_t    PlayerWord1064(uint32_t player);

    /* 0x4B9BD0 (thiscall, two stack arguments: the player and the value; ret 8): the fighting strength of a player, set by
       the script command SetFightingStrength. Players 1..8 only. A value above 0 is scaled to the record (value * 256 / 100,
       signed); the result is raised to the record's +0xBA0 when it is below it and capped at 0x180 otherwise; a value of 0
       or less stores 0. The result goes to +0x1124, then S4R_PlayerStat_Update runs for the player. */
    void        SetFightingStrength(int player, int value);

    /* the fighting strength of a player: the value at +0xBC0 of the record, set by S4R_PlayerStat_Update (read by the script
       command GetOffenceFightingStrength). Players 1..8 only. */
    int         PlayerFightingStrength(int player);

    /* 0x4B8D40 (thiscall, no arguments; ret 0): Reset, then the two statistic passes 0x4B9F50 and 0x4BA040 (UpdatePlayers) on
       this, in that order. The names of the two passes are not known; they are called through their addresses. */
    void        ResetAll();
    /* 0x4B9560 (thiscall, two stack arguments: the player and the kind; ret 8): the dword at +0x764 + 4 * kind of the player's
       block (stride 0x1128). The name is a guess: the field's meaning is not known. */
    uint32_t    PlayerKindWord764(uint32_t player, uint32_t kind);
    /* 0x4B94C0 (thiscall, three stack arguments: the player, the kind and the amount; ret 0xC; returns eax = the address of the
       kind-83 entry of the player's kindWord764 table, the second counter): adds the amount to kindWord764[kind] and then to the
       second counter. Kinds are not checked. The names are guesses. */
    uint32_t   *AddToKindWord764(uint32_t player, uint32_t kind, uint32_t amount);
    /* 0x4B9510 (thiscall, three stack arguments; ret 0xC; the same return as AddToKindWord764): subtracts the amount from the same
       two counters, in the same order. */
    uint32_t   *SubtractFromKindWord764(uint32_t player, uint32_t kind, uint32_t amount);
    /* 0x4B9470 (thiscall, two stack arguments: the player and the kind; ret 8): the dword at +0x614 + 4 * kind of the player's
       block (stride 0x1128): the kind table that AddToKindCounters adds to. The name is a guess. */
    uint32_t    PlayerKindWord614(uint32_t player, uint32_t kind);
    /* 0x4B91F0 (thiscall, two stack arguments: the player and the slot; ret 8): the dword at +0x114 + 4 * slot of the player's
       block (stride 0x1128): the slot table that CountPlayerSlot counts in. The name is a guess. */
    uint32_t    PlayerSlotWord114(uint32_t player, uint32_t slot);
    /* 0x4B97D0 (thiscall, two stack arguments: the player and the slot; ret 8): the dword at +0xB84 + 4 * slot of the player's
       block (stride 0x1128): the third slot table of AddToSlotTable3. The name is a guess. */
    uint32_t    PlayerSlotWordB84(uint32_t player, uint32_t slot);

    /* 0x4B8FD0 (thiscall, two stack arguments: the player and the slot; ret 8): the dword at +0xAB8 + 4 * slot of the player's block
       (stride 0x1128): the second slot table that AddToSlot (0x4B8F80) adds to. The name is a guess. */
    uint32_t    PlayerSlotWordAB8(uint32_t player, uint32_t slot);
    /* 0x4B9260 (thiscall, one stack argument: the player; ret 4): the sum of the dwords +0x114 + 4 * kind of the player's block over
       the kinds 0..66 whose class byte (the table at 0x72E0B4, indexed by the kind) is 1 to 6 (PlayerSlotWord114 per kind). Guess. */
    uint32_t    PlayerSumSlotWord114Classes1To6(uint32_t player);
    /* 0x4BA1C0 (thiscall, one stack argument: the player; ret 4): the sum of the dwords +0x6CC, +0x6D0 and +0x6D4 of the player's block. */
    uint32_t    PlayerSumAt6CC(uint32_t player);
    /* 0x4BA1F0 (thiscall, one stack argument: the player; ret 4): the sum of the dwords +0xAE0, +0xAF4, +0xB0C and +0xB3C of the player's
       block. The field names are unknown. */
    uint32_t    PlayerSumAtAE0(uint32_t player);
    /* 0x4BA230 (thiscall, one stack argument: the player; ret 4): the sum of the dwords +0xADC, +0xAE4 and +0xB18 of the player's block.
       The field names are unknown. */
    uint32_t    PlayerSumAtADC(uint32_t player);
    /* 0x4B9F50 (thiscall, no arguments; ret 0): the first pass of ResetAll. Reads the player count once; with a count of 0 or less nothing
       happens. The share is 0x300 / (count + 4) (signed, computed once). For each player p = 1..count, the record rec = this + 0x112C +
       0x1128 * (p - 1) gets the dword at rec + 0xBA0 = 0x100 when the player's race (CPlayerInfo +4) is 3, else the share; then
       S4R_PlayerStat_Update runs on the record. The name is a guess. */
    void        SetPlayerShares();
    /* 0x4B7360 (cdecl, two arguments: the player and the slot; ret 0; static): the coded dword of the slot in the table at 0x7D1B98
       (index slot + 36 * player), XOR (0xBDBDBE07 - slot * 0x38567497). 0 for a player outside 1..count or a slot of 8 and up.
       The name is a guess; the script getter at 0x486960 (S4R_LuaStatValueC) reads it. */
    static uint32_t CodedSlotWordTable(uint32_t player, uint32_t slot);
};

alignas(8) inline uint8_t CStatistic::s_storage[0x9A70];
}

/* the savegame stream functions, the bodies of vtable slots 0 and 1 (CStatistic.cpp; stdcall, object and stream, ret 8) */
void CC_STDCALL S4R_CStatistic_Load(game::statistics::CStatistic *self, void *stream); /* 0x4B8D60 */
void CC_STDCALL S4R_CStatistic_Save(game::statistics::CStatistic *self, void *stream);  /* 0x4B8DE0 */

game::statistics::CStatistic *CC_THISCALL S4R_CStatistic_Construct(game::statistics::CStatistic *self);
void CC_THISCALL S4R_CStatistic_CopyStartValues(game::statistics::CStatistic *self);
void CC_THISCALL S4R_CStatistic_CopyPlayerTables(game::statistics::CStatistic *self); /* 0x4BA7A0 */
void CC_THISCALL S4R_CStatistic_Reset(game::statistics::CStatistic *self);
void CC_THISCALL S4R_CStatistic_AddToRecordA04(game::statistics::CStatistic *self, int player, int amount); /* 0x4B9630 */
void CC_THISCALL S4R_CStatistic_Assign(game::statistics::CStatistic *self, game::statistics::CStatistic *src);
void CC_THISCALL S4R_CStatistic_Add(game::statistics::CStatistic *self, int player, int kind, int amount);
void CC_THISCALL S4R_CStatistic_Subtract(game::statistics::CStatistic *self, int player, int kind, int amount);
uint32_t CC_THISCALL S4R_CStatistic_KindCount(game::statistics::CStatistic *self, uint32_t player, uint32_t kind); /* 0x4B8F00 (ret 8) */
uint32_t CC_THISCALL S4R_CStatistic_AddWeightedAmount(game::statistics::CStatistic *self, uint32_t player, uint32_t race,
                                                      uint32_t kind, int32_t amount); /* 0x4B9FC0 (ret 0x10) */
uint32_t CC_THISCALL S4R_CStatistic_AddToPlayerSums(game::statistics::StatisticPlayerRecord *rec, uint32_t player, uint32_t w3, uint32_t w2, uint32_t w4,
                                                    uint32_t flag); /* 0x4B9C50 (ret 0x14; ecx = the player's block) */
void CC_THISCALL S4R_CStatistic_RemoveOfKind(game::statistics::CStatistic *self, int player, int kind, int amount); /* 0x4B9330 */
uint32_t CC_THISCALL S4R_CStatistic_KindCountAt22C(game::statistics::CStatistic *self, uint32_t player, uint32_t kind); /* 0x4B93A0 (ret 8) */
/* 0x4B93D0 (thiscall, two stack arguments; ret 8): thunk to CStatistic::KindWord764PlusCountAt22C */
uint32_t CC_THISCALL S4R_CStatistic_KindWord764PlusCountAt22C(game::statistics::CStatistic *self, uint32_t player, uint32_t kind);
/* 0x4B95E0 (thiscall, two stack arguments; ret 8): thunk to CStatistic::AddToPlayerWord9FC; returns the eax of the original */
uint32_t *CC_THISCALL S4R_CStatistic_AddToPlayerWord9FC(game::statistics::CStatistic *self, uint32_t player, uint32_t amount);
void CC_THISCALL S4R_CStatistic_CountPlayerSlot(game::statistics::CStatistic *self, uint32_t player, uint32_t slot); /* 0x4B91A0 (ret 8) */
void CC_THISCALL S4R_CStatistic_AddToSlot(game::statistics::CStatistic *self, uint32_t player, uint32_t slot, uint32_t amount); /* 0x4B8F80 (ret 0xC) */
void CC_THISCALL S4R_CStatistic_AddToSlotTable3(game::statistics::CStatistic *self, uint32_t player, uint32_t slot, uint32_t amount); /* 0x4B9780 (ret 0xC) */
void CC_THISCALL S4R_CStatistic_CountEvent(game::statistics::CStatistic *self, int player, int kind);
/* the hook entry of UncountEvent: thiscall, two stack arguments (ret 8; 0x4B90B0) */
void CC_THISCALL S4R_CStatistic_UncountEvent(game::statistics::CStatistic *self, int player, int kind);
void CC_THISCALL S4R_CStatistic_CountKindTable1(game::statistics::CStatistic *self, int player, int kind);
void CC_THISCALL S4R_CStatistic_CountKindTable2(game::statistics::CStatistic *self, int player, int kind);
void CC_THISCALL S4R_CStatistic_CountKindTable3(game::statistics::CStatistic *self, int player, int kind);
void CC_THISCALL S4R_CStatistic_CountKindTable4(game::statistics::CStatistic *self, int player, int kind);
/* 0x4B9420 (thiscall, three stack arguments; ret 0xC): thunk to CStatistic::AddToKindCounters; returns the eax of the original */
uint32_t CC_THISCALL S4R_CStatistic_AddToKindCounters(game::statistics::CStatistic *self, uint32_t player, uint32_t kind, int32_t amount);
/* 0x4B94C0 (thiscall, three stack arguments; ret 0xC): thunk to CStatistic::AddToKindWord764; returns the eax of the original */
uint32_t *CC_THISCALL S4R_CStatistic_AddToKindWord764(game::statistics::CStatistic *self, uint32_t player, uint32_t kind, uint32_t amount);
/* 0x4B9510 (thiscall, three stack arguments; ret 0xC): thunk to CStatistic::SubtractFromKindWord764; returns the eax of the original */
uint32_t *CC_THISCALL S4R_CStatistic_SubtractFromKindWord764(game::statistics::CStatistic *self, uint32_t player, uint32_t kind, uint32_t amount);

/* the per-tick update, 0x4ba120 and its parts (CStatistic.cpp) */
void CC_THISCALL S4R_Statistic_Update(char *self);
void CC_THISCALL S4R_Statistic_UpdateLand(char *self);
void CC_THISCALL S4R_Statistic_UpdateValues(char *self);
void CC_THISCALL S4R_Statistic_UpdatePlayers(char *self);
void CC_THISCALL S4R_PlayerStat_Update(game::statistics::StatisticPlayerRecord *rec, int player);
int CC_CDECL S4R_PlayerMana(int player);
int CC_CDECL S4R_StatValueB(int player);
/* 0x4B7760 (cdecl, ret 0): thunk to CStatistic::AddMana */
uint32_t CC_CDECL S4R_CStatistic_AddMana(uint32_t player, uint32_t amount);
/* 0x4B7480 (cdecl, ret 0): thunk to CStatistic::AddClampedAmountB; returns the eax of the original */
uint32_t CC_CDECL S4R_CStatistic_AddClampedAmountB(uint32_t player);
/* 0x4B7800 (cdecl, ret 0): thunk to CStatistic::TrySubtractMana; returns the whole eax of the original */
uint32_t CC_CDECL S4R_CStatistic_TrySubtractMana(uint32_t player, uint32_t value);
/* 0x4B7310 (cdecl, two arguments; ret 0): thunk to CStatistic::SlotWordOrOne */
int32_t CC_CDECL S4R_CStatistic_SlotWordOrOne(uint32_t player, uint32_t slot);
/* 0x4B7540 (cdecl, three arguments; ret 0): thunk to CStatistic::SlotCount */
int32_t CC_CDECL S4R_CStatistic_SlotCount(uint32_t player, uint32_t slot, uint32_t flags);
/* 0x4B7430 (cdecl, ret 0): thunk to CStatistic::AddClampedAmount */
void CC_CDECL S4R_CStatistic_AddClampedAmount(uint32_t player);
/* 0x4B77A0 (cdecl, ret 0): thunk to CStatistic::SubtractMana */
uint32_t CC_CDECL S4R_CStatistic_SubtractMana(uint32_t player, uint32_t amount);
/* 0x4B7500 (cdecl, ret 0): thunk to CStatistic::SubtractClampedAmount; returns the eax of 0x4B77A0 as the original */
uint32_t CC_CDECL S4R_CStatistic_SubtractClampedAmount(uint32_t player);
/* 0x4B9610 (thiscall, one stack argument; ret 4): thunk to CStatistic::PlayerWord8 */
uint32_t CC_THISCALL S4R_CStatistic_PlayerWord8(game::statistics::CStatistic *self, uint32_t player);

/* 0x4B9BB0 (thiscall, one stack argument; ret 4): thunk to CStatistic::PlayerWordBC8 */
uint32_t CC_THISCALL S4R_CStatistic_PlayerWordBC8(game::statistics::CStatistic *self, uint32_t player);

/* 0x4B9220 (thiscall, one stack argument; ret 4): thunk to CStatistic::PlayerWord220 */
uint32_t CC_THISCALL S4R_CStatistic_PlayerWord220(game::statistics::CStatistic *self, uint32_t player);
/* 0x4B9240 (thiscall, one stack argument; ret 4): thunk to CStatistic::PlayerSettlerEventsClass0 */
uint32_t CC_THISCALL S4R_CStatistic_SettlerEventsClass0(game::statistics::CStatistic *self, uint32_t player);
/* 0x4B92A0 (thiscall, one stack argument; ret 4): thunk to CStatistic::PlayerSettlerEventsOther */
uint32_t CC_THISCALL S4R_CStatistic_SettlerEventsOther(game::statistics::CStatistic *self, uint32_t player);
/* 0x4B94A0 (thiscall, one stack argument; ret 4): thunk to CStatistic::PlayerWord760 */
uint32_t CC_THISCALL S4R_CStatistic_PlayerWord760(game::statistics::CStatistic *self, uint32_t player);
/* 0x4B98A0 (thiscall, one stack argument; ret 4): thunk to CStatistic::PlayerKind1ByAttackerTotal */
uint32_t CC_THISCALL S4R_CStatistic_Kind1ByAttackerTotal(game::statistics::CStatistic *self, uint32_t player);
/* 0x4B9940 (thiscall, one stack argument; ret 4): thunk to CStatistic::PlayerKind1ByOwnerTotal */
uint32_t CC_THISCALL S4R_CStatistic_Kind1ByOwnerTotal(game::statistics::CStatistic *self, uint32_t player);
/* 0x4B9980 (thiscall, one stack argument; ret 4): thunk to CStatistic::PlayerWordE40 */
uint32_t CC_THISCALL S4R_CStatistic_PlayerWordE40(game::statistics::CStatistic *self, uint32_t player);
/* 0x4B9960 (thiscall, one stack argument; ret 4): thunk to CStatistic::IncrementPlayerWordE40 */
void CC_THISCALL S4R_CStatistic_IncrementPlayerWordE40(game::statistics::CStatistic *self, uint32_t player);
/* 0x4BA2A0 (thiscall, three stack arguments; ret 0xC): thunk to CStatistic::CountPlayerKindPair */
void CC_THISCALL S4R_CStatistic_CountPlayerKindPair(game::statistics::CStatistic *self, uint32_t first, uint32_t second, uint32_t kind);
/* 0x4B9680 (thiscall, three stack arguments; ret 0xC): thunk to CStatistic::AddToTableB68AndB80 (returns the address as eax) */
uint32_t CC_THISCALL S4R_CStatistic_AddToTableB68AndB80(game::statistics::CStatistic *self, uint32_t player, uint32_t kind, uint32_t amount);
/* 0x4BA300 (thiscall, one stack argument; ret 4): thunk to CStatistic::PlayerSumAt430 */
uint32_t CC_THISCALL S4R_CStatistic_PlayerSumAt430(game::statistics::CStatistic *self, uint32_t player);
/* 0x4BA330 (thiscall, one stack argument; ret 4): thunk to CStatistic::PlayerSumAt57C */
uint32_t CC_THISCALL S4R_CStatistic_PlayerSumAt57C(game::statistics::CStatistic *self, uint32_t player);
/* 0x4B9A20 (thiscall, one stack argument; ret 4): thunk to CStatistic::PlayerKind24ByAttackerTotal */
uint32_t CC_THISCALL S4R_CStatistic_Kind24ByAttackerTotal(game::statistics::CStatistic *self, uint32_t player);
/* 0x4B9AC0 (thiscall, one stack argument; ret 4): thunk to CStatistic::PlayerKind24ByOwnerTotal */
uint32_t CC_THISCALL S4R_CStatistic_Kind24ByOwnerTotal(game::statistics::CStatistic *self, uint32_t player);
/* 0x4B9B00 (thiscall, one stack argument; ret 4): thunk to CStatistic::PlayerStrengthBase */
uint32_t CC_THISCALL S4R_CStatistic_StrengthBase(game::statistics::CStatistic *self, uint32_t player);
uint32_t CC_THISCALL S4R_CStatistic_StrengthBaseAfterLand(game::statistics::CStatistic *self, uint32_t player); /* 0x4B9B40 */
/* 0x4B9B20 (thiscall, one stack argument; ret 4): thunk to CStatistic::PlayerMaxDisplayStrength */
uint32_t CC_THISCALL S4R_CStatistic_MaxDisplayStrength(game::statistics::CStatistic *self, uint32_t player);
/* 0x4B9B90 (thiscall, one stack argument; ret 4): thunk to CStatistic::PlayerWord1068 */
uint32_t CC_THISCALL S4R_CStatistic_PlayerWord1068(game::statistics::CStatistic *self, uint32_t player);
/* 0x4BA280 (thiscall, one stack argument; ret 4): thunk to CStatistic::PlayerWord106C */
uint32_t CC_THISCALL S4R_CStatistic_PlayerWord106C(game::statistics::CStatistic *self, uint32_t player);
/* 0x4B9B70 (thiscall, one stack argument; ret 4): thunk to CStatistic::PlayerWord1064 */
uint32_t CC_THISCALL S4R_CStatistic_PlayerWord1064(game::statistics::CStatistic *self, uint32_t player);
/* 0x4B8F30 (thiscall, two stack arguments; ret 8): thunk to CStatistic::StartKindCount */
uint32_t CC_THISCALL S4R_CStatistic_StartKindCount(game::statistics::CStatistic *self, uint32_t player, uint32_t kind);

/* 0x4B9BD0 (thiscall, two stack arguments; ret 8): thunk to CStatistic::SetFightingStrength */
void CC_THISCALL S4R_CStatistic_SetFightingStrength(game::statistics::CStatistic *self, int player, int value);

/* 0x4B8D40 (thiscall, no arguments; ret 0): thunk to CStatistic::ResetAll */
void CC_THISCALL S4R_CStatistic_ResetAll(game::statistics::CStatistic *self);
/* 0x4B9560 (thiscall, two stack arguments; ret 8): thunk to CStatistic::PlayerKindWord764 */
uint32_t CC_THISCALL S4R_CStatistic_PlayerKindWord764(game::statistics::CStatistic *self, uint32_t player, uint32_t kind);
/* 0x4B9470 (thiscall, two stack arguments; ret 8): thunk to CStatistic::PlayerKindWord614 */
uint32_t CC_THISCALL S4R_CStatistic_PlayerKindWord614(game::statistics::CStatistic *self, uint32_t player, uint32_t kind);
/* 0x4B91F0 (thiscall, two stack arguments; ret 8): thunk to CStatistic::PlayerSlotWord114 */
uint32_t CC_THISCALL S4R_CStatistic_PlayerSlotWord114(game::statistics::CStatistic *self, uint32_t player, uint32_t slot);
/* 0x4B97D0 (thiscall, two stack arguments; ret 8): thunk to CStatistic::PlayerSlotWordB84 */
uint32_t CC_THISCALL S4R_CStatistic_PlayerSlotWordB84(game::statistics::CStatistic *self, uint32_t player, uint32_t slot);

/* 0x4B8FD0 (thiscall, two stack arguments; ret 8): thunk to CStatistic::PlayerSlotWordAB8 */
uint32_t CC_THISCALL S4R_CStatistic_PlayerSlotWordAB8(game::statistics::CStatistic *self, uint32_t player, uint32_t slot);
/* 0x4B9260 (thiscall, one stack argument; ret 4): thunk to CStatistic::PlayerSumSlotWord114Classes1To6 */
uint32_t CC_THISCALL S4R_CStatistic_PlayerSumSlotWord114Classes1To6(game::statistics::CStatistic *self, uint32_t player);
/* 0x4BA1C0 (thiscall, one stack argument; ret 4): thunk to CStatistic::PlayerSumAt6CC */
uint32_t CC_THISCALL S4R_CStatistic_PlayerSumAt6CC(game::statistics::CStatistic *self, uint32_t player);
/* 0x4BA1F0 (thiscall, one stack argument; ret 4): thunk to CStatistic::PlayerSumAtAE0 */
uint32_t CC_THISCALL S4R_CStatistic_PlayerSumAtAE0(game::statistics::CStatistic *self, uint32_t player);
/* 0x4BA230 (thiscall, one stack argument; ret 4): thunk to CStatistic::PlayerSumAtADC */
uint32_t CC_THISCALL S4R_CStatistic_PlayerSumAtADC(game::statistics::CStatistic *self, uint32_t player);
/* 0x4B9F50 (thiscall, no arguments; ret 0): thunk to CStatistic::SetPlayerShares */
void CC_THISCALL S4R_CStatistic_SetPlayerShares(game::statistics::CStatistic *self);
/* 0x4B7360 (cdecl, two arguments; ret 0): thunk to CStatistic::CodedSlotWordTable; returns the eax of the original */
uint32_t CC_CDECL S4R_CStatistic_CodedSlotWordTable(uint32_t player, uint32_t slot);

#endif
