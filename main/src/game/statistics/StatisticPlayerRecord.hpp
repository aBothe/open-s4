/* game/statistics/StatisticPlayerRecord.hpp - the per-player record of CStatistic (0x1128 bytes, see CStatistic.hpp).
   players[p] of CStatistic is at this + 4 + 0x1128 * p; the offsets below are record offsets (the offset from that record).
   The raw offsets of the original functions that read a field through the object (this + 0x1128 * p + X, e.g. the getters)
   are X - 4 here. Only the fields with evidence are named; the rest is padding, listed in the comments.
   Names are guesses where the comment says so. */
#ifndef S4R_STATISTICPLAYERRECORD_HPP
#define S4R_STATISTICPLAYERRECORD_HPP

#include <stdint.h>
#include <stddef.h>

namespace game::statistics {

struct StatisticPlayerRecord {
    /* +0x000: the (player, kind) pair counts, a dword per kind at +4 * kind (CountEvent). Extent not known. The dword at +4 is the
       word of PlayerWord8 (the name is a guess). */
    uint8_t  pairCounts[0x10C];
    /* +0x10C: the total of CountEvent (the original's +0x110 of the block). */
    uint32_t eventTotal;
    /* +0x110: the slot table of CountPlayerSlot, a dword per kind 0..66 (PlayerSumSlotWord114Classes1To6 sums the 67). */
    uint32_t slotCount[67];
    /* +0x21C: the total of the slot table (CountPlayerSlot, +0x220 of the block). */
    uint32_t slotTotal;
    /* +0x220: settler events of kind class 0 (CountEvent, +0x224 of the block). */
    uint32_t settlerEventsClass0;
    /* +0x224: settler events of the other kind classes (CountEvent, +0x228 of the block). */
    uint32_t settlerEventsOther;
    /* +0x228 .. +0x60B: three tables of 83 dwords (+0x228 RemoveOfKind's byKind, +0x374 CountPlayerKindPair's first counter,
       +0x4C0 its second counter). Not declared yet. */
    uint8_t  pad228[0x60C - 0x228];
    /* +0x60C: the total of RemoveOfKind's table (+0x610 of the block). */
    uint32_t removeKindTotal;
    /* +0x610: the kind table of AddToKindCounters, 83 dwords (+0x614 of the block; kind 83 is the dword at +0x75C). */
    uint32_t kindCounters[83];
    /* +0x75C: the second counter of AddToKindCounters (+0x760 of the block). */
    uint32_t kindCounterTotal;
    /* +0x760: the word table of PlayerKindWord764 (+0x764 of the block), kind k at +4 * k. Entry 83 (+0x8AC) is also the second
       counter of AddToKindWord764 and SubtractFromKindWord764; its meaning is a guess (a total). Kinds above 83 are not checked
       by the original and overrun into the next fields. */
    uint32_t kindWord764[84];
    /* +0x8B0 .. +0x9FB: fields that are not declared yet. */
    uint8_t  pad8B0[0x9FC - 0x8B0];
    /* +0x9FC: the dword that AddToPlayerWord9FC (0x4B95E0) adds to (raw offset 0xA00 from CStatistic; the name is a guess). */
    uint32_t playerWord9FC;
    /* +0xA00: the dword that AddToRecordA04 adds to (+0xA04 of the block). */
    int32_t  addRecordA04;
    /* +0xA04: the count of each kind (43 dwords, +0xA08 of the block; Add, Subtract, KindCount). Signed, as the original compares them. */
    int32_t  kindCount[43];
    /* +0xAB0: the total of the kind counts (Add and Subtract, +0xAB4 of the block). */
    int32_t  kindCountTotal;
    /* +0xAB4 .. +0xB5F: the slot table of AddToSlot (+0xAB8 of the block) and other fields. Not declared. */
    uint8_t  padAB4[0xB60 - 0xAB4];
    /* +0xB60: the total of AddToSlot (+0xB64 of the block). */
    uint32_t slotTotalB;
    /* +0xB64 .. +0xB7B: the table of AddToTableB68AndB80 (+0xB68 of the block). Not declared. */
    union {
        uint8_t padB64[0xB7C - 0xB64];
        int32_t tableB68[(0xB7C - 0xB64) / 4];
    };
    /* +0xB7C: the total of AddToTableB68AndB80 (+0xB80 of the block). */
    uint32_t tableB68Total;
    /* +0xB80 .. +0xB97: the slot table of AddToSlotTable3 (+0xB84 of the block). Not declared. */
    uint8_t  padB80[0xB98 - 0xB80];
    /* +0xB98: the total of AddToSlotTable3 (+0xB9C of the block). */
    uint32_t slotTotalC;
    /* +0xB9C: a dword that the strength getter reads (PlayerStrengthBase reads +0xBA0 of the block, i.e. this one). Not named. */
    uint32_t pad_B9C;
    /* +0xBA0: the strength base: SetFightingStrength raises to it, SetPlayerShares stores the share here, and the update reads it. */
    uint32_t strengthBase;
    /* +0xBA4 .. +0xBAC: the sums of AddToPlayerSums (w3, w2, w4). */
    uint32_t sumW3;
    uint32_t sumW2;
    uint32_t sumW4;
    /* +0xBB0 .. +0xBB8: the flagged sums of AddToPlayerSums (w3, w2, w4), added when the flag byte is set. */
    uint32_t flaggedSumW3;
    uint32_t flaggedSumW2;
    uint32_t flaggedSumW4;
    /* +0xBBC: the display value of the update (100 when the value is below 101, else half of the excess over 100, plus 100). */
    uint32_t displayStrength;
    /* +0xBC0: the fighting strength, set by the update (PlayerFightingStrength reads it). */
    uint32_t fightingStrength;
    /* +0xBC4: the total of the sums of AddToPlayerSums (w3 + w2 + w4 added to it). */
    uint32_t sumTotal;
    /* +0xBC8 .. +0xC1B: fields that are not declared yet. */
    uint8_t  padBC8[0xC1C - 0xBC8];
    /* +0xC1C: the kind table of CountKindTable1, 67 dwords (block +0xC20; kinds 0x43 and up are not counted). */
    uint32_t kindTable1[67];
    /* +0xD28: the total of CountKindTable1 (+0xD2C of the block; PlayerKind1ByAttackerTotal reads it). */
    uint32_t kindTable1Total;
    /* +0xD2C: the kind table of CountKindTable2, 67 dwords (block +0xD30; kinds 0x43 and up are not counted). */
    uint32_t kindTable2[67];
    /* +0xE38: the total of CountKindTable2 (+0xE3C of the block; PlayerKind1ByOwnerTotal reads it). */
    uint32_t kindTable2Total;
    /* +0xE3C .. +0xF4B: fields that are not declared yet (the table of CountKindTable3 starts at block +0xE44, no kind check,
       extent not known; PlayerWordE40 reads the dword at +0xE3C, the original's read). */
    uint8_t  padE3C[0xF4C - 0xE3C];
    /* +0xF4C: the total of CountKindTable3 (+0xF50 of the block; PlayerKind24ByAttackerTotal reads it). */
    uint32_t kindTable3Total;
    /* +0xF50 .. +0x105B: fields that are not declared yet (the table of CountKindTable4 starts at block +0xF54, no kind check). */
    uint8_t  padF50[0x105C - 0xF50];
    /* +0x105C: the total of CountKindTable4 (+0x1060 of the block; PlayerKind24ByOwnerTotal reads it). */
    uint32_t kindTable4Total;
    /* +0x1060 .. +0x106F: fields that are not declared yet. */
    uint8_t  pad1060[0x106C - 0x1060];
    /* +0x106C: the dword read by CStatistic::PlayerWord106C (0x4BA280); the name is a guess */
    uint32_t playerWord106C;
    /* +0x1070: the maximum of the display value kept by the update (PlayerMaxDisplayStrength reads it at +0x1070). */
    uint32_t maxDisplayStrength;
    /* +0x1074: the maximum of the value of the update; AddToPlayerSums reads it before the update runs. */
    uint32_t maxStrength;
    /* +0x1078 .. +0x1123: the copy of the kind counts (43 dwords) made by CopyStartValues (+0x107C of the block). */
    uint32_t startKindCount[43];
    /* +0x1124: the strength set by SetFightingStrength (the update reads it when it is positive). */
    uint32_t forcedStrength;
};
static_assert(offsetof(StatisticPlayerRecord, pairCounts) == 0x000, "pairCounts");
static_assert(offsetof(StatisticPlayerRecord, eventTotal) == 0x10C, "eventTotal");
static_assert(offsetof(StatisticPlayerRecord, slotCount) == 0x110, "slotCount");
static_assert(offsetof(StatisticPlayerRecord, slotTotal) == 0x21C, "slotTotal");
static_assert(offsetof(StatisticPlayerRecord, settlerEventsClass0) == 0x220, "settlerEventsClass0");
static_assert(offsetof(StatisticPlayerRecord, settlerEventsOther) == 0x224, "settlerEventsOther");
static_assert(offsetof(StatisticPlayerRecord, removeKindTotal) == 0x60C, "removeKindTotal");
static_assert(offsetof(StatisticPlayerRecord, kindCounters) == 0x610, "kindCounters");
static_assert(offsetof(StatisticPlayerRecord, kindCounterTotal) == 0x75C, "kindCounterTotal");
static_assert(offsetof(StatisticPlayerRecord, kindWord764) == 0x760, "kindWord764");
static_assert(offsetof(StatisticPlayerRecord, playerWord9FC) == 0x9FC, "playerWord9FC");
static_assert(offsetof(StatisticPlayerRecord, addRecordA04) == 0xA00, "addRecordA04");
static_assert(offsetof(StatisticPlayerRecord, kindCount) == 0xA04, "kindCount");
static_assert(offsetof(StatisticPlayerRecord, kindCountTotal) == 0xAB0, "kindCountTotal");
static_assert(offsetof(StatisticPlayerRecord, slotTotalB) == 0xB60, "slotTotalB");
static_assert(offsetof(StatisticPlayerRecord, tableB68Total) == 0xB7C, "tableB68Total");
static_assert(offsetof(StatisticPlayerRecord, slotTotalC) == 0xB98, "slotTotalC");
static_assert(offsetof(StatisticPlayerRecord, strengthBase) == 0xBA0, "strengthBase");
static_assert(offsetof(StatisticPlayerRecord, sumW3) == 0xBA4, "sumW3");
static_assert(offsetof(StatisticPlayerRecord, flaggedSumW3) == 0xBB0, "flaggedSumW3");
static_assert(offsetof(StatisticPlayerRecord, displayStrength) == 0xBBC, "displayStrength");
static_assert(offsetof(StatisticPlayerRecord, fightingStrength) == 0xBC0, "fightingStrength");
static_assert(offsetof(StatisticPlayerRecord, sumTotal) == 0xBC4, "sumTotal");
static_assert(offsetof(StatisticPlayerRecord, maxDisplayStrength) == 0x1070, "maxDisplayStrength");
static_assert(offsetof(StatisticPlayerRecord, maxStrength) == 0x1074, "maxStrength");
static_assert(offsetof(StatisticPlayerRecord, startKindCount) == 0x1078, "startKindCount");
static_assert(offsetof(StatisticPlayerRecord, kindTable1) == 0xC1C, "kindTable1");
static_assert(offsetof(StatisticPlayerRecord, kindTable1Total) == 0xD28, "kindTable1Total");
static_assert(offsetof(StatisticPlayerRecord, kindTable2) == 0xD2C, "kindTable2");
static_assert(offsetof(StatisticPlayerRecord, kindTable2Total) == 0xE38, "kindTable2Total");
static_assert(offsetof(StatisticPlayerRecord, kindTable3Total) == 0xF4C, "kindTable3Total");
static_assert(offsetof(StatisticPlayerRecord, kindTable4Total) == 0x105C, "kindTable4Total");
static_assert(offsetof(StatisticPlayerRecord, forcedStrength) == 0x1124, "forcedStrength");
static_assert(sizeof(StatisticPlayerRecord) == 0x1128, "StatisticPlayerRecord is 0x1128 bytes");

} /* namespace game::statistics */

#endif
