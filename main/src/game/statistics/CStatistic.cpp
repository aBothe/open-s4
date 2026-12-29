/**
 * @file CStatistic.cpp
 * @brief CStatistic: the statistics of the running game (at 0x795938)
 * @details
 *   CStatistic: construction, copy and the per-player statistic blocks (stride 0x1128). CopyStartValues (0x4BA860, once
 *   per run): the block at +0xA08 of each of the nine player records is copied to +0x107C. The base constructor, reset
 *   and assign are also used by CEndStatistic (CEndStatistic.cpp). The per-kind counters are in
 *   CStatistic_KindCounters.cpp.
 */

/*
 * CStatistic.cpp - CStatistic (the statistics of the running game, at 0x795938): construction, copy and the
 * update every game tick (0x4BA120 and its parts), with the per-player statistic (0x4B9CE0)
 */
#include "config/MagicConfigTables.hpp"
#include "game/roles/settlers/CPriestRole.hpp"
#include "game/statistics/StatisticKindBlock.hpp"
#include "game/info/CPlayerInfo.hpp"
#include "game/statistics/PlayerCounterRecord.hpp"
#include "game/map/MapVisibility.hpp"
#include "s4.h"
#include "game/map/CTiling.hpp"
#include "game/statistics/CStatistic.hpp"
#include "game/ai/CAIMain.hpp"
#include "game/CGameSettings.hpp"
#include "game/CGameType.hpp"
#include "game/roles/buildings/BuildingTypeTable.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "game/ecosector/CEcoSectorManager.hpp"
#include "game/CPlayerManager.hpp"
#include "game/objects/TypeByteTable.hpp"
#include "game/RaceKind.hpp"
#include "io/stream/CMemStream.hpp"
using game::CGameSettings;
using game::CGameType;
using game::buildings::CBuildingLists;
using game::statistics::CStatistic;
using game::statistics::PlayerCounterRecord;
using game::statistics::StatisticPlayerRecord;

/* the update reads the record's dwords as signed ints, as the original does; the members are declared unsigned (same bits) */
static int32_t &AsInt(uint32_t &word) { return reinterpret_cast<int32_t &>(word); }


static_assert(sizeof(CStatistic) == 0x9A70, "CStatistic layout");
static_assert(offsetof(CStatistic, players) == 0x04, "players");
static_assert(offsetof(CStatistic, tail) == 0x9A6C, "tail");
static_assert(sizeof(CStatistic) == sizeof CStatistic::s_storage, "CStatistic storage");

/* ------------------------------------------------------------------------ */
/* CStatistic                                                                */
/* ------------------------------------------------------------------------ */

/* the values are zeroed; the vptr is the class's own, stored by the compiler */
CStatistic::CStatistic() { Reset(); }

/* 0x4B8D00 */
CStatistic *CStatistic::Construct()
{
    ::new (static_cast<void *>(this)) CStatistic();
    return this;
}

#define STREAM_READ(stream, buf, count) \
    (reinterpret_cast<io::stream::CMemStream *>(stream)->Read((buf), (count)))
#define STREAM_READ_INDEX(stream, min, max) \
    (reinterpret_cast<io::stream::CMemStream *>(stream)->ReadIndex((min), (max)))
#define STREAM_READ_DWORD_EXPECT(stream, value) \
    (reinterpret_cast<io::stream::CMemStream *>(stream)->ReadDwordExpect((value)))
#define STREAM_WRITE(stream, buf, count) \
    (reinterpret_cast<io::stream::CMemStream *>(stream)->WriteBytes((buf), (count)))
#define STREAM_WRITE_DWORD(stream, value) \
    (reinterpret_cast<io::stream::CMemStream *>(stream)->WriteDword((value)))
#define STREAM_WRITE_TAG(stream, tag) \
    (reinterpret_cast<io::stream::CMemStream *>(stream)->WriteTag((tag)))

/* The stream calls use the slot layout of CMemStream (io/stream): slot 0 reads bytes (stdcall: stream, buf, count), slot 3
 * reads a dword that must equal the value (stdcall: stream, value), slot 4 writes bytes (stdcall: stream, buf, count), slot 6
 * writes a dword (stdcall: stream, value). Slots 1 and 5 are used as the listing calls them; their meaning is not named here. */

/* 0x4B8D60 (CStatistic::Load, vtable slot 0 of CStatistic and CEndStatistic; stdcall, object and stream; ret 8). The
 * object is the first stack argument; ecx is not read. Listing: Reset (0x4B8D20); the tag 0x2D6EBB9B (slot 3); the version
 * is slot 1 (stream, 3, 4); the record size is 0x1124 when the version is 3, else slot 1 (stream, 0, 0x1128); nine reads
 * of the record size through slot 0 at this + 4 + 0x1128 * p; when the version is 4 or more, the tag 0x2D6EBBFB (slot 3). */
void CC_STDCALL S4R_CStatistic_Load(CStatistic *self, void *stream)
{
    self->CStatistic::Load(stream);
    S4R_NO_TAIL_JUMP();
}

void CC_STDCALL CStatistic::Load(void *stream)
{
    Reset();
    STREAM_READ_DWORD_EXPECT(stream, 0x2D6EBB9Bu);
    uint32_t version = STREAM_READ_INDEX(stream, 3, 4);
    uint32_t recordSize;
    if (version == 3)
        recordSize = 0x1124;
    else
        recordSize = STREAM_READ_INDEX(stream, 0, 0x1128);
    char *block = reinterpret_cast<char *>(this) + 4;
    for (int p = 0; p < 9; p++) {
        STREAM_READ(stream, block, recordSize);
        block += 0x1128;
    }
    if (version >= 4)
        STREAM_READ_DWORD_EXPECT(stream, 0x2D6EBBFBu);
}

/* 0x4B8DE0 (CStatistic::Save, vtable slot 1 of CStatistic and CEndStatistic; stdcall, object and stream; ret 8). Listing:
 * CStatistic::Update (0x4BA120) on the object; the tag 0x2D6EBB9B (slot 6); slot 5 (stream, 4); slot 5 (stream, 0x1128);
 * the 0x9A68 bytes at this + 4 (slot 4); the tag 0x2D6EBBFB (slot 6). */
void CC_STDCALL S4R_CStatistic_Save(CStatistic *self, void *stream)
{
    self->CStatistic::Save(stream);
    S4R_NO_TAIL_JUMP();
}

void CC_STDCALL CStatistic::Save(void *stream)
{
    S4R_Statistic_Update(reinterpret_cast<char *>(this));
    STREAM_WRITE_TAG(stream, 0x2D6EBB9Bu);
    STREAM_WRITE_DWORD(stream, 4);
    STREAM_WRITE_DWORD(stream, 0x1128);
    STREAM_WRITE(stream, reinterpret_cast<char *>(this) + 4, 0x9A68);
    STREAM_WRITE_TAG(stream, 0x2D6EBBFBu);
}

/* 0x4B8D20 */
void CStatistic::Reset()
{
    __builtin_memset(players, 0, sizeof players);
    tail = 0;
}

/* 0x4BA180 (ret 4): the source is brought up to date first (CStatistic::Update, CGameRun.cpp) */
void CStatistic::Assign(CStatistic *src)
{
    S4R_Statistic_Update((char *)src);
    __builtin_memcpy(players, src->players, sizeof players);
    tail = src->tail;
}

/* 0x4BA860 */
void CStatistic::CopyStartValues()
{
    if (CStatistic::StartValuesCopiedFlag())
        return;
    CStatistic::StartValuesCopiedFlag() = 1;
    for (int p = 0; p < 9; p++)
        __builtin_memcpy(players[p].startKindCount, players[p].kindCount, sizeof players[p].kindCount);
}
void CC_THISCALL S4R_CStatistic_CopyStartValues(CStatistic *self) { self->CopyStartValues(); }

/* copies count dwords from src to dst, and adds each copied value to total (the original's copy-then-add loop: the sum uses
   the value just copied; src and dst do not overlap in any of the four tables) */
static void CopyAndSumDwords(const uint32_t *src, uint32_t *dst, unsigned count, uint32_t &total)
{
    for (unsigned k = 0; k < count; k++) {
        dst[k] = src[k];
        total += src[k];
    }
}

/* 0x4BA7A0 (thiscall, no argument; ret 0): the snapshot loop of the update for players 1..8 (player 0 is not touched). For each
   record, in this order (the listing's four loops, one after the other):
     - the 67 dwords of pairCounts (+0x000) to slotCount (+0x110); the sum goes to slotTotal (+0x21C);
     - the 83 dwords at +0x228 to kindCounters (+0x610); the sum goes to kindCounterTotal (+0x75C);
     - the 6 dwords at +0xB64 to +0xB80; the sum goes to slotTotalC (+0xB98);
     - the 43 kind counts (+0xA04) to +0xAB4; the sum goes to slotTotalB (+0xB60).
   The totals are added to, not reset. The source at +0x228 and the source and destination at +0xB64 and +0xAB4 are record
   fields that are not declared (padding in StatisticPlayerRecord); they are read as dwords here, as the original does. */
void CStatistic::CopyPlayerTables()
{
    for (int p = 1; p <= 8; p++) {
        StatisticPlayerRecord &r = players[p];
        CopyAndSumDwords(reinterpret_cast<const uint32_t *>(r.pairCounts), r.slotCount, 67, r.slotTotal);
        CopyAndSumDwords(reinterpret_cast<const uint32_t *>(r.pad228), r.kindCounters, 83, r.kindCounterTotal);
        CopyAndSumDwords(reinterpret_cast<const uint32_t *>(r.padB64), reinterpret_cast<uint32_t *>(r.padB80), 6, r.slotTotalC);
        CopyAndSumDwords(reinterpret_cast<const uint32_t *>(r.kindCount), reinterpret_cast<uint32_t *>(r.padAB4), 43, r.slotTotalB);
    }
}
void CC_THISCALL S4R_CStatistic_CopyPlayerTables(CStatistic *self) { self->CopyPlayerTables(); }

/* The player records: the block of the player p is at this + 0x1128 * p; a kind's count is the dword at +0xA08 + 4 * kind of the
   record, and the total of the kinds is the 44th dword of the block (+0xAB4, the index 0x2B). */

/* 0x4B8E30 (ret 0xC): adds the amount to the player's count of the kind and to the total. Until the start values are copied
   (the byte 0x79F3C4 is 0), the new count is also written to the start block at +0x107C (the same kind's dword). */
void CStatistic::Add(int player, int kind, int amount)
{
    StatisticPlayerRecord &rec = players[player];
    rec.kindCount[kind] += amount;
    rec.kindCountTotal += amount;
    if (CStatistic::StartValuesCopiedFlag() == 0)
        rec.startKindCount[kind] = rec.kindCount[kind];
}

/* 0x4B8EA0 (ret 0xC): takes off the amount, but no more than the count of the kind (the count never goes below zero by this),
   and the same amount comes off the total. The start block is not changed. */
void CStatistic::Subtract(int player, int kind, int amount)
{
    StatisticPlayerRecord &rec = players[player];
    int32_t *count = &rec.kindCount[kind];
    int value = *count;
    int taken = amount;
    if (value < taken)
        taken = value;
    *count = value - taken;
    rec.kindCountTotal -= taken;
}

/* 0x4B8F00 (thiscall, two stack arguments: the player and the kind; ret 8): the dword at +0xA08 + 4 * kind of the player's block
   (stride 0x1128). The original indexes the table with kind + 1098 * player, which is the same offset. Add and Subtract change
   this dword; the eax is the value. */
uint32_t CStatistic::KindCount(uint32_t player, uint32_t kind)
{
    return players[player].kindCount[kind];
}

uint32_t CC_THISCALL S4R_CStatistic_KindCount(CStatistic *self, uint32_t player, uint32_t kind)
{
    const uint32_t result = self->KindCount(player, kind);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4B8F30 (thiscall, two stack arguments: the player and the kind; ret 8): the dword at +0x107C + 4 * kind of the player's block,
   stride 0x1128 (index kind + 1098 * player). The original computes the address as this + 0x107C + 4 * (kind + 1098 * player). */
uint32_t game::statistics::CStatistic::StartKindCount(uint32_t player, uint32_t kind)
{
    return players[player].startKindCount[kind];
}

/* 0x4B8F30: thunk to CStatistic::StartKindCount (thiscall, ret 8) */
uint32_t CC_THISCALL S4R_CStatistic_StartKindCount(game::statistics::CStatistic *self, uint32_t player, uint32_t kind)
{
    const uint32_t result = self->StartKindCount(player, kind);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_CStatistic_Add(CStatistic *self, int player, int kind, int amount) { self->Add(player, kind, amount); }
void CC_THISCALL S4R_CStatistic_Subtract(CStatistic *self, int player, int kind, int amount) { self->Subtract(player, kind, amount); }

CStatistic *CC_THISCALL S4R_CStatistic_Construct(CStatistic *self) { return self->Construct(); }
void CC_THISCALL S4R_CStatistic_Reset(CStatistic *self) { self->Reset(); }

/* 0x4B9630 (thiscall, two stack arguments; ret 8): adds the amount to the dword at +0xA04 of the player's record (stride 0x1128) */
void CStatistic::AddToRecordA04(int player, int amount)
{
    players[player].addRecordA04 += amount;
}

void CC_THISCALL S4R_CStatistic_AddToRecordA04(CStatistic *self, int player, int amount)
{
    self->AddToRecordA04(player, amount);
    S4R_NO_TAIL_JUMP();
}
void CC_THISCALL S4R_CStatistic_Assign(CStatistic *self, CStatistic *src) { self->Assign(src); }

/* ------------------------------------------------------------------------ */
/* 0x4BA120: CStatistic, per tick                                            */
/* ------------------------------------------------------------------------ */

/* a record of 0x1128 bytes per player p at this + 4 + 0x1128 * p (player 0 unused) */

/* 0x4BA0B0: land share in percent (the tiling's area of the player * 100 / all land), and its maximum */
void CC_THISCALL S4R_Statistic_UpdateLand(char *self)
{
    int n = game::CPlayerManager::NumPlayers();
    for (int p = 1; p <= n; p++) {
        int *share = (int *)((char *)self + 0x1CC8 + 0x1128 * (p - 1));
        int *best  = (int *)((char *)self + 0x2198 + 0x1128 * (p - 1));
        *share     = game::map::CTiling::Current()->PlayerLand(p);
        int total  = game::map::CTiling::Current()->LandTotal();
        int v      = *share * 100 / total;
        *share     = v;
        *best      = *best > v ? *best : v;
    }
}

/* 0x4b72f0: the mana of player p (no range check, as the original): the word at 0x7D1B6C + 0x90 * p,
   an EncodedMana */
int CC_CDECL S4R_PlayerMana(int player)
{
    return (int)PlayerCounterRecord::Of(static_cast<uint32_t>(player)).mana04.Get();
}

/* 0x4b74d0: the second coded value of player p, 0 when p is not in 1..count: the word at 0x7D1B70 + 0x90 * p,
   XOR 0x17A65B3C */
int CC_CDECL S4R_StatValueB(int player)
{
    if ((unsigned)(player - 1) >= (unsigned)game::CPlayerManager::NumPlayers())
        return 0;
    return (int)(*reinterpret_cast<const uint32_t *>(reinterpret_cast<const uint8_t *>(&::game::CPlayerManager::GameData(static_cast<int>(player)).keyBlock) + 8) ^ 0x17A65B3Cu);
}

/* 0x4B7310 (cdecl, two arguments: the player and the slot; ret 0). The player must be in 1..NumPlayers and the slot in 0..7, else
   the value is 1. The coded word is the dword at 0x7D1B78 + 4 * (slot + 36 * player), i.e. +0x10 + 4 * slot of the player's record,
   XOR the key (-1 - slot) * 0x6CB89CBB. The decoded value is returned when it is at least 1, else 1. */
int32_t game::statistics::CStatistic::SlotWordOrOne(uint32_t player, uint32_t slot)
{
    if (player - 1u >= static_cast<uint32_t>(game::CPlayerManager::NumPlayers()))
        return 1;
    if (slot >= 8u)
        return 1;
    const uint32_t key = (0xFFFFFFFFu - slot) * 0x6CB89CBBu;
    const uint32_t word = PlayerCounterRecord::Slot(player, slot);
    const int32_t value = static_cast<int32_t>(word ^ key);
    return value >= 1 ? value : 1;
}

/* 0x4B7540 (cdecl, three arguments: the player, the slot and the flags; ret 0). Returns 0 when the player (1..NumPlayers), the table
   index of the race (the dword at 0x7D19B4 + 0x30 * player, below 5) or the slot (below 8) is out of range, and 99 when flags bit 0
   is set. Otherwise the count is cached in the record (0x7D1B68 + 0x90 * player) at +0x50 + 4 * slot: when the word at +0 has bit 0
   set, that bit is cleared and the eight cached counts become -1; a cached count of 0 or more is returned (flags bit 1 is not looked
   at before the cache, as in the original). The count is computed from G1 = dword 0x795338, G2 = dword 0x795868 and the table at
   0x5D78D8 (a pointer per race; its dwords from index 2 are the weights):
     s = (flags >> 1) & 1;  e1 = ((G1 >> s) << 8) / 100;
     w = weight[slot] clamped to 1..1000;  q = ((G2 + 100) * w) / 100;
     a = the mana (record +4);  d = slot word XOR (-1 - slot) * 0x6CB89CBB.
   When e1 > 0 and a >= d >> s: do { a -= d >> s; d = min(d + (d * e1 >> 8), q) (d + 1 when that adds nothing); } while count < 99 and
   a >= d >> s. Otherwise, when a >= d >> s: do { a -= d >> s; } while count < 99 and a >= d >> s. The count is cached and returned. */
int32_t game::statistics::CStatistic::SlotCount(uint32_t player, uint32_t slot, uint32_t flags)
{
    if (player - 1u >= static_cast<uint32_t>(game::CPlayerManager::NumPlayers()))
        return 0;
    const uint32_t race = static_cast<uint32_t>(game::CPlayerManager::Info(static_cast<int>(player)).race);
    if (race >= 5u)
        return 0;
    if (slot >= 8u)
        return 0;
    if ((flags & 1u) != 0)
        return 99;

    PlayerCounterRecord &record = PlayerCounterRecord::Of(player);
    if ((record.flags00 & 1u) != 0) {
        record.flags00 &= ~1u; /* and al,0xFE: only bit 0 changes */
        for (uint32_t k = 0; k < 8; ++k)
            record.cache50[k] = -1;
    }
    if (record.cache50[slot] >= 0)
        return record.cache50[slot];

    const int32_t s = static_cast<int32_t>((flags >> 1) & 1u);
    const int32_t g1 = game::roles::settlers::CPriestRole::SpellRaiseBase();
    const int32_t x1 = static_cast<int32_t>(static_cast<uint32_t>(g1 >> s) << 8);
    const int32_t e1 = x1 / 100;
    const int32_t *weights = ::config::MagicConfigTables::Rows(::config::MagicConfigTables::SpellCosts)[race];
    int32_t w = weights[2 + slot];
    if (w >= 1) {
        if (w > 1000)
            w = 1000;
    } else {
        w = 1;
    }
    const int32_t g2 = game::roles::settlers::CPriestRole::SpellLimitBase();
    const int32_t x2 = static_cast<int32_t>((static_cast<uint32_t>(g2) + 100u) * static_cast<uint32_t>(w));
    const int32_t q = x2 / 100;
    const uint32_t slotWord = PlayerCounterRecord::Slot(player, slot);
    int32_t d = static_cast<int32_t>(slotWord ^ ((0xFFFFFFFFu - slot) * 0x6CB89CBBu));
    int32_t a = static_cast<int32_t>(record.mana04.Get());

    int32_t result = 0;
    if (e1 > 0) {
        if (a >= (d >> s)) {
            do {
                a -= d >> s;
                ++result;
                int32_t next = static_cast<int32_t>(static_cast<uint32_t>(d) * static_cast<uint32_t>(e1)) >> 8;
                next = d + next;
                if (next == d)
                    next = d + 1;
                if (next > q)
                    next = q;
                d = next;
            } while (result < 99 && a >= (d >> s));
        }
    } else if (a >= (d >> s)) {
        do {
            a -= d >> s;
            ++result;
        } while (result < 99 && a >= (d >> s));
    }
    record.cache50[slot] = result;
    return result;
}

/* 0x4B7310: thunk to CStatistic::SlotWordOrOne (cdecl, ret 0) */
int32_t CC_CDECL S4R_CStatistic_SlotWordOrOne(uint32_t player, uint32_t slot)
{
    int32_t result = game::statistics::CStatistic::SlotWordOrOne(player, slot);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4B7540: thunk to CStatistic::SlotCount (cdecl, ret 0) */
int32_t CC_CDECL S4R_CStatistic_SlotCount(uint32_t player, uint32_t slot, uint32_t flags)
{
    int32_t result = game::statistics::CStatistic::SlotCount(player, slot, flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4B7760 (cdecl, two arguments; ret 0): the add to the mana of player p; the record at 0x7D1B68 + 0x90 * p
   (the word at +0 gets bit 0 set; the value at +4 is decoded, the amount is added (32 bits) and it is coded again).
   Players outside 1..count do nothing (the unsigned test as the original). */
uint32_t game::statistics::CStatistic::AddMana(uint32_t player, uint32_t amount)
{
    if (player - 1u >= (uint32_t)game::CPlayerManager::NumPlayers())
        return player;
    PlayerCounterRecord &rec = PlayerCounterRecord::Of(player);
    rec.flags00 |= 1u;
    rec.mana04.Add(amount);
    return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&rec));
}

/* 0x4B7760: thunk to CStatistic::AddMana (cdecl, ret 0) */
uint32_t CC_CDECL S4R_CStatistic_AddMana(uint32_t player, uint32_t amount)
{
    const uint32_t result = CStatistic::AddMana(player, amount); /* the eax the original leaves */
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0 here (no tail jump to the static body) */
    return result;
}

/* 0x4B77A0 (cdecl, two arguments; ret 0): the subtract sibling of AddMana. The record is 0x7D1B68 + 0x90 * p; the word at +0
   gets bit 0 set; the decoded value (the EncodedMana at +4) is reduced by the amount, or set to 0 when it is below the amount
   (unsigned compare, as the original); it is coded again. Players outside 1..count do nothing (the unsigned test). */
uint32_t game::statistics::CStatistic::SubtractMana(uint32_t player, uint32_t amount)
{
    if (player - 1u >= (uint32_t)game::CPlayerManager::NumPlayers())
        return player;
    PlayerCounterRecord &rec = PlayerCounterRecord::Of(player);
    rec.flags00 |= 1u;
    rec.mana04.Subtract(amount);
    return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&rec));
}

/* 0x4B77A0: thunk to CStatistic::SubtractMana (cdecl, ret 0) */
uint32_t CC_CDECL S4R_CStatistic_SubtractMana(uint32_t player, uint32_t amount)
{
    const uint32_t result = CStatistic::SubtractMana(player, amount); /* the eax the original leaves */
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0 here (no tail jump to the static body) */
    return result;
}

/* the global amount of AddClampedAmount (an int; its name is not known) */

/* 0x4B7430 (cdecl, one argument; ret 0): the amount is the global clamped to 1..99 (signed compares, as the original).
   It is added to the mana (AddMana, which checks the player) and then to the word at +8 of the player's
   record (0x7D1B68 + 0x90 * p, the second value's word at 0x7D1B70), XOR 0x17A65B3C coded. The second add has no
   range check on the player, as the original. */
void game::statistics::CStatistic::AddClampedAmount(uint32_t player)
{
    int32_t amount = CStatistic::ClampedAmount();
    if (amount < 1)
        amount = 1;
    else if (amount > 99)
        amount = 99;
    AddMana(player, static_cast<uint32_t>(amount));
    PlayerCounterRecord &rec = PlayerCounterRecord::Of(player);
    rec.statValueB = ((rec.statValueB ^ 0x17A65B3Cu) + static_cast<uint32_t>(amount)) ^ 0x17A65B3Cu;
}

/* 0x4B7430: thunk to CStatistic::AddClampedAmount (cdecl, ret 0) */
void CC_CDECL S4R_CStatistic_AddClampedAmount(uint32_t player)
{
    CStatistic::AddClampedAmount(player);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0 here (no tail jump to the static body) */
}

/* the global int of AddClampedAmountB (an int; its name is not known) */

/* 0x4B7480 (cdecl, one argument: the player; ret 0): the amount is the global clamped to 0..999 (signed compares: below 0 gives 0,
   above 999 gives 999). AddMana takes it on the player's mana (it checks the player); then the word at +8 of the
   record (0x7D1B68 + 0x90 * p) gets it added, XOR 0x17A65B3C coded, with no range check on the player. The original leaves the
   record address in eax after its last computation, so the result is 0x7D1B68 + 0x90 * p. */
uint32_t game::statistics::CStatistic::AddClampedAmountB(uint32_t player)
{
    int32_t amount = CStatistic::ClampedAddendB();
    if (amount < 0)
        amount = 0;
    else if (amount > 999)
        amount = 999;
    AddMana(player, static_cast<uint32_t>(amount));
    PlayerCounterRecord &rec = PlayerCounterRecord::Of(player);
    rec.statValueB = ((rec.statValueB ^ 0x17A65B3Cu) + static_cast<uint32_t>(amount)) ^ 0x17A65B3Cu;
    return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&rec));
}

/* 0x4B7480: thunk to CStatistic::AddClampedAmountB (cdecl, ret 0; returns the eax of the original) */
uint32_t CC_CDECL S4R_CStatistic_AddClampedAmountB(uint32_t player)
{
    const uint32_t result = CStatistic::AddClampedAmountB(player);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4B7800 (cdecl, two arguments: the player and the value; ret 0). The eax is kept whole, as the original leaves it:
   (1) the player outside 1..count: eax is the player, its low byte cleared (the xor al, al of the exit);
   (2) the decoded value (the EncodedMana at +4) below the value: eax is the record address, low byte cleared; nothing
       is written;
   (3) else the word at +0 gets bit 0 set, the value at +4 becomes (decoded - value) coded again, and eax is the record address
       with the low byte 1 (mov al, 1). */
uint32_t game::statistics::CStatistic::TrySubtractMana(uint32_t player, uint32_t value)
{
    if (player - 1u >= (uint32_t)game::CPlayerManager::NumPlayers())
        return player & 0xFFFFFF00u;
    PlayerCounterRecord &rec = PlayerCounterRecord::Of(player);
    const uint32_t address = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&rec));
    const uint32_t counter = rec.mana04.Get();
    if (counter < value)
        return address & 0xFFFFFF00u;
    rec.flags00 |= 1u;
    rec.mana04.Subtract(value); /* counter >= value here */
    return (address & 0xFFFFFF00u) | 1u;
}

/* 0x4B7800: thunk to CStatistic::TrySubtractMana (cdecl, ret 0; returns the whole eax of the original) */
uint32_t CC_CDECL S4R_CStatistic_TrySubtractMana(uint32_t player, uint32_t value)
{
    const uint32_t result = CStatistic::TrySubtractMana(player, value);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* the global int of SubtractClampedAmount (its name is not known) */

/* 0x4B7500 (cdecl, one argument: the player; ret 0): the amount is the global clamped to 1..999 (signed compares, as the original);
   SubtractMana takes it off the player's mana. The eax left by 0x4B77A0 is the return value: the player when the
   player is outside 1..count (the callee leaves before the record), else the record address 0x7D1B68 + 0x90 * p. */
uint32_t game::statistics::CStatistic::SubtractClampedAmount(uint32_t player)
{
    int32_t amount = CStatistic::ClampedSubtrahend();
    if (amount < 1)
        amount = 1;
    else if (amount > 999)
        amount = 999;
    SubtractMana(player, static_cast<uint32_t>(amount));
    if (player - 1u >= (uint32_t)game::CPlayerManager::NumPlayers())
        return player;
    return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&PlayerCounterRecord::Of(player)));
}

/* 0x4B7500: thunk to CStatistic::SubtractClampedAmount (cdecl, returns the eax of the original) */
uint32_t CC_CDECL S4R_CStatistic_SubtractClampedAmount(uint32_t player)
{
    const uint32_t result = CStatistic::SubtractClampedAmount(player);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4B9610 (thiscall on the statistics object, one stack argument: the player; ret 4): the dword at +8 of the player's
   block, the blocks have a stride of 0x1128 (the player index is not checked, as the original). It is the helper that
   CEcoManager slot 71 calls with its result. The name is a guess: the field's meaning is not known. */
uint32_t game::statistics::CStatistic::PlayerWord8(uint32_t player)
{
    return *reinterpret_cast<const uint32_t *>(reinterpret_cast<const uint8_t *>(this) + player * 0x1128u + 8u);
}

/* 0x4B9610: thunk to CStatistic::PlayerWord8 (thiscall, ret 4) */
uint32_t CC_THISCALL S4R_CStatistic_PlayerWord8(game::statistics::CStatistic *self, uint32_t player)
{
    const uint32_t result = self->PlayerWord8(player);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 here (no tail jump to the member) */
    return result;
}

/* 0x4B9BB0 (thiscall on the statistics object, one stack argument: the player; ret 4): the dword at +0xBC8 of the player's
   block, the blocks have a stride of 0x1128 (the player index is not checked, as the original). The name is a guess:
   the field's meaning is not known. */
uint32_t game::statistics::CStatistic::PlayerWordBC8(uint32_t player)
{
    return *reinterpret_cast<const uint32_t *>(reinterpret_cast<const uint8_t *>(this) + player * 0x1128u + 0xBC8u);
}

/* 0x4B9BB0: thunk to CStatistic::PlayerWordBC8 (thiscall, ret 4) */
uint32_t CC_THISCALL S4R_CStatistic_PlayerWordBC8(game::statistics::CStatistic *self, uint32_t player)
{
    const uint32_t result = self->CStatistic::PlayerWordBC8(player);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4B9220 (thiscall on the statistics object, one stack argument: the player; ret 4): the dword at +0x220 of the player's
   block, the blocks have a stride of 0x1128 (the player index is not checked, as the original). The name is a guess:
   the field's meaning is not known. */
uint32_t game::statistics::CStatistic::PlayerWord220(uint32_t player)
{
    return players[player].slotTotal;
}

/* 0x4B91A0 (thiscall, two stack arguments: the player and the slot; ret 8): one count of the slot. The player's kind table
   (dwords from +0x114, index = slot) and its total (+0x220) both go up; the block stride is 0x1128. */
void game::statistics::CStatistic::CountPlayerSlot(uint32_t player, uint32_t slot)
{
    uint8_t *block = reinterpret_cast<uint8_t *>(this) + player * 0x1128u;
    ++reinterpret_cast<uint32_t *>(block + 0x114u)[slot];
    ++players[player].slotTotal;
}

/* 0x4B8F80 (thiscall, three stack arguments: the player, the slot and the amount; ret 0xC): the player's second slot table
   (dwords from +0xAB8, index = slot) and the dword at +0xB64 of the player's block go up by the amount. The +0xB64 field's
   name is not known (dummy). The only caller, CProductionPileRole::CountStatistics (0x41C270), is void. */
void game::statistics::CStatistic::AddToSlot(uint32_t player, uint32_t slot, uint32_t amount)
{
    uint8_t *block = reinterpret_cast<uint8_t *>(this) + player * 0x1128u;
    reinterpret_cast<uint32_t *>(block + 0xAB8u)[slot] += amount;
    players[player].slotTotalB += amount;
}

CC_THISCALL void S4R_CStatistic_AddToSlot(game::statistics::CStatistic *self, uint32_t player, uint32_t slot, uint32_t amount)
{
    self->AddToSlot(player, slot, amount);
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

/* 0x4B9780 (thiscall, three stack arguments: the player, the slot and the amount; ret 0xC): the player's third slot table (dwords
   from +0xB84, index = slot) and the dword at +0xB9C of the player's block go up by the amount. Both names are not known (dummy). */
void game::statistics::CStatistic::AddToSlotTable3(uint32_t player, uint32_t slot, uint32_t amount)
{
    uint8_t *block = reinterpret_cast<uint8_t *>(this) + player * 0x1128u;
    reinterpret_cast<uint32_t *>(block + 0xB84u)[slot] += amount;
    players[player].slotTotalC += amount;
}

CC_THISCALL void S4R_CStatistic_AddToSlotTable3(game::statistics::CStatistic *self, uint32_t player, uint32_t slot, uint32_t amount)
{
    self->AddToSlotTable3(player, slot, amount);
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

/* 0x4B91A0 */
void CC_THISCALL S4R_CStatistic_CountPlayerSlot(game::statistics::CStatistic *self, uint32_t player, uint32_t slot)
{
    self->CountPlayerSlot(player, slot);
    /* not a tail call: keeps the ret 8 of this function visible to tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

/* 0x4B9220: thunk to CStatistic::PlayerWord220 (thiscall, ret 4) */
uint32_t CC_THISCALL S4R_CStatistic_PlayerWord220(game::statistics::CStatistic *self, uint32_t player)
{
    const uint32_t result = self->PlayerWord220(player);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4B9240 (thiscall, one stack argument: the player; ret 4): the dword at +0x224 of the player's block
   (stride 0x1128). CountEvent (0x4B9020) adds one here for a settler event of kind class 0 (the total is +0x110). */
uint32_t game::statistics::CStatistic::PlayerSettlerEventsClass0(uint32_t player)
{
    return players[player].settlerEventsClass0;
}

/* 0x4B9240: thunk to CStatistic::PlayerSettlerEventsClass0 (thiscall, ret 4) */
uint32_t CC_THISCALL S4R_CStatistic_SettlerEventsClass0(game::statistics::CStatistic *self, uint32_t player)
{
    const uint32_t result = self->PlayerSettlerEventsClass0(player);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4B92A0 (thiscall, one stack argument: the player; ret 4): the dword at +0x228 of the player's block
   (stride 0x1128). CountEvent adds one here for a settler event of the other kind classes; the classes 1, 6, 7 and 14 count only the total. */
uint32_t game::statistics::CStatistic::PlayerSettlerEventsOther(uint32_t player)
{
    return players[player].settlerEventsOther;
}

/* 0x4B92A0: thunk to CStatistic::PlayerSettlerEventsOther (thiscall, ret 4) */
uint32_t CC_THISCALL S4R_CStatistic_SettlerEventsOther(game::statistics::CStatistic *self, uint32_t player)
{
    const uint32_t result = self->PlayerSettlerEventsOther(player);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4B94A0 (thiscall on the statistics object, one stack argument: the player; ret 4): the dword at +0x760 of the player's
   block, the blocks have a stride of 0x1128 (the player index is not checked, as the original). The name is a guess:
   the field's meaning is not known. */
uint32_t game::statistics::CStatistic::PlayerWord760(uint32_t player)
{
    return players[player].kindCounterTotal;
}

/* 0x4B98A0 (thiscall, one stack argument: the player; ret 4): the total of table 1 (+0xD2C of the player's block).
   Table 1 (CountKindTable1, +0xC20) counts the kills of kind 1 by the attacker, per object type (CMapObjectMgr_Kill.cpp). */
uint32_t game::statistics::CStatistic::PlayerKind1ByAttackerTotal(uint32_t player)
{
    return players[player].kindTable1Total;
}

/* 0x4B9940 (thiscall, one stack argument: the player; ret 4): the total of table 2 (+0xE3C of the player's block).
   Table 2 (CountKindTable2, +0xD30) counts the kills of kind 1 by the owner of the object (the owner nibble), per object type. */
uint32_t game::statistics::CStatistic::PlayerKind1ByOwnerTotal(uint32_t player)
{
    return players[player].kindTable2Total;
}

/* 0x4B9980 (thiscall on the statistics object, one stack argument: the player; ret 4): the dword at +0xE40 of the player's
   block, the blocks have a stride of 0x1128 (the player index is not checked, as the original). The name is a guess:
   the field's meaning is not known. */
uint32_t game::statistics::CStatistic::PlayerWordE40(uint32_t player)
{
    return *reinterpret_cast<const uint32_t *>(reinterpret_cast<const uint8_t *>(this) + player * 0x1128u + 0xE40u);
}

/* 0x4B9960 (thiscall on the statistics object, one stack argument: the player; ret 4). The original computes the counter's address
   (this + 0x1128 * player + 0xE40) in eax and increments it in place (inc dword [eax]); eax is not read by the caller (the only
   caller is CMilitaryBuildingRole::Slot29, which writes eax again before reading it), so this is a void member. */
void game::statistics::CStatistic::IncrementPlayerWordE40(uint32_t player)
{
    ++*reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(this) + player * 0x1128u + 0xE40u);
}

/* 0x4BA2A0 (thiscall, three stack arguments: first, second, kind; ret 0xC). The index of each counter is kind + 1098 * player (dwords),
   so the byte offsets are 0x378 + 4 * kind + 0x1128 * first and 0x4C4 + 4 * kind + 0x1128 * second. Both are incremented in place.
   The original leaves the address of the second counter in eax (not reproduced; no caller reads it). */
void game::statistics::CStatistic::CountPlayerKindPair(uint32_t first, uint32_t second, uint32_t kind)
{
    uint8_t *const self = reinterpret_cast<uint8_t *>(this);
    ++*reinterpret_cast<uint32_t *>(self + 0x378u + 4u * (kind + 1098u * first));
    ++*reinterpret_cast<uint32_t *>(self + 0x4C4u + 4u * (kind + 1098u * second));
}

/* 0x4B9680 (thiscall, three stack arguments: player, kind, amount; ret 0xC): the dword at +0xB68 + 4 * (kind + 1098 * player) gets the
   amount, then the dword at +0xB80 of the player's block (stride 0x1128) gets it too. The original leaves the address of the second
   dword in eax, which is returned. Names are dummies. */
uint32_t *game::statistics::CStatistic::AddToTableB68AndB80(uint32_t player, uint32_t kind, uint32_t amount)
{
    uint8_t *const self = reinterpret_cast<uint8_t *>(this);
    *reinterpret_cast<uint32_t *>(self + 0xB68u + 4u * (kind + 1098u * player)) += amount;
    uint32_t *const total = &players[player].tableB68Total;
    *total += amount;
    return total;
}

/* 0x4BA300 (thiscall, one stack argument: the player; ret 4): the dwords +0x430, +0x434 and +0x438 of the player's block, summed */
uint32_t game::statistics::CStatistic::PlayerSumAt430(uint32_t player)
{
    const uint8_t *const rec = reinterpret_cast<const uint8_t *>(this) + 0x1128u * player;
    return *reinterpret_cast<const uint32_t *>(rec + 0x430u) + *reinterpret_cast<const uint32_t *>(rec + 0x434u)
           + *reinterpret_cast<const uint32_t *>(rec + 0x438u);
}

/* 0x4BA330 (thiscall, one stack argument: the player; ret 4): the dwords +0x57C, +0x580 and +0x584 of the player's block, summed */
uint32_t game::statistics::CStatistic::PlayerSumAt57C(uint32_t player)
{
    const uint8_t *const rec = reinterpret_cast<const uint8_t *>(this) + 0x1128u * player;
    return *reinterpret_cast<const uint32_t *>(rec + 0x57Cu) + *reinterpret_cast<const uint32_t *>(rec + 0x580u)
           + *reinterpret_cast<const uint32_t *>(rec + 0x584u);
}

/* 0x4B9A20 (thiscall, one stack argument: the player; ret 4): the total of table 3 (+0xF50 of the player's block).
   Table 3 (CountKindTable3, +0xE44) counts the kills of kinds 2 and 4 by the attacker, per object type. */
uint32_t game::statistics::CStatistic::PlayerKind24ByAttackerTotal(uint32_t player)
{
    return players[player].kindTable3Total;
}

/* 0x4B9AC0 (thiscall, one stack argument: the player; ret 4): the total of table 4 (+0x1060 of the player's block).
   Table 4 (CountKindTable4, +0xF54) counts the kills of kinds 2 and 4 by the owner of the object, per object type. */
uint32_t game::statistics::CStatistic::PlayerKind24ByOwnerTotal(uint32_t player)
{
    return players[player].kindTable4Total;
}

/* 0x4B9B00 (thiscall, one stack argument: the player; ret 4): the strength base (+0xBA0 of the player's block).
   SetFightingStrength raises the new strength to this value when it is below it (the name is a guess). */
uint32_t game::statistics::CStatistic::PlayerStrengthBase(uint32_t player)
{
    /* the dword at record +0xB9C (the block's +0xBA0), which UpdateLand writes as the land share; the original reads this one, not
       strengthBase (+0xBA0 of the record), so it stays as pad_B9C */
    return players[player].pad_B9C;
}

/* 0x4B9B40 (thiscall, one stack argument: the player; ret 4): the land update (S4R_Statistic_UpdateLand, 0x4BA0B0, thiscall, no
   arguments, rebuilt) runs first, then the strength base is read as PlayerStrengthBase does. The name is a guess. */
uint32_t game::statistics::CStatistic::PlayerStrengthBaseAfterLand(uint32_t player)
{
    S4R_Statistic_UpdateLand(reinterpret_cast<char *>(this));
    return PlayerStrengthBase(player);
}

/* 0x4B9B20 (thiscall, one stack argument: the player; ret 4): a maximum kept by the statistics update (+0x1070 of the
   player's block; the name is a guess). */
uint32_t game::statistics::CStatistic::PlayerMaxDisplayStrength(uint32_t player)
{
    return *reinterpret_cast<const uint32_t *>(reinterpret_cast<const uint8_t *>(this) + player * 0x1128u + 0x1070u);
}

/* 0x4B9B90 (thiscall on the statistics object, one stack argument: the player; ret 4): the dword at +0x1068 of the player's
   block, the blocks have a stride of 0x1128 (the player index is not checked, as the original). The name is a guess:
   the field's meaning is not known. */
uint32_t game::statistics::CStatistic::PlayerWord1068(uint32_t player)
{
    return *reinterpret_cast<const uint32_t *>(reinterpret_cast<const uint8_t *>(this) + player * 0x1128u + 0x1068u);
}

/* 0x4B9B70 (thiscall on the statistics object, one stack argument: the player; ret 4): the dword at +0x1064 of the player's
   block, the blocks have a stride of 0x1128 (the player index is not checked, as the original). The name is a guess:
   the field's meaning is not known. */
uint32_t game::statistics::CStatistic::PlayerWord1064(uint32_t player)
{
    return *reinterpret_cast<const uint32_t *>(reinterpret_cast<const uint8_t *>(this) + player * 0x1128u + 0x1064u);
}

/* 0x4B9B70: thunk to CStatistic::PlayerWord1064 (thiscall, ret 4) */
uint32_t CC_THISCALL S4R_CStatistic_PlayerWord1064(game::statistics::CStatistic *self, uint32_t player)
{
    const uint32_t result = self->PlayerWord1064(player);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4B94A0: thunk to CStatistic::PlayerWord760 (thiscall, ret 4) */
uint32_t CC_THISCALL S4R_CStatistic_PlayerWord760(game::statistics::CStatistic *self, uint32_t player)
{
    const uint32_t result = self->PlayerWord760(player);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4B98A0: thunk to CStatistic::PlayerKind1ByAttackerTotal (thiscall, ret 4) */
uint32_t CC_THISCALL S4R_CStatistic_Kind1ByAttackerTotal(game::statistics::CStatistic *self, uint32_t player)
{
    const uint32_t result = self->PlayerKind1ByAttackerTotal(player);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4B9940: thunk to CStatistic::PlayerKind1ByOwnerTotal (thiscall, ret 4) */
uint32_t CC_THISCALL S4R_CStatistic_Kind1ByOwnerTotal(game::statistics::CStatistic *self, uint32_t player)
{
    const uint32_t result = self->PlayerKind1ByOwnerTotal(player);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4B9980: thunk to CStatistic::PlayerWordE40 (thiscall, ret 4) */
uint32_t CC_THISCALL S4R_CStatistic_PlayerWordE40(game::statistics::CStatistic *self, uint32_t player)
{
    const uint32_t result = self->PlayerWordE40(player);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4B9960: thunk to CStatistic::IncrementPlayerWordE40 (thiscall, ret 4) */
void CC_THISCALL S4R_CStatistic_IncrementPlayerWordE40(game::statistics::CStatistic *self, uint32_t player)
{
    self->IncrementPlayerWordE40(player);
    S4R_NO_TAIL_JUMP();
}

/* 0x4BA2A0: thunk to CStatistic::CountPlayerKindPair (thiscall, ret 0xC) */
void CC_THISCALL S4R_CStatistic_CountPlayerKindPair(game::statistics::CStatistic *self, uint32_t first, uint32_t second, uint32_t kind)
{
    self->CountPlayerKindPair(first, second, kind);
    S4R_NO_TAIL_JUMP();
}

/* 0x4B9680: thunk to CStatistic::AddToTableB68AndB80 (thiscall, ret 0xC; eax = the address returned) */
uint32_t CC_THISCALL S4R_CStatistic_AddToTableB68AndB80(game::statistics::CStatistic *self, uint32_t player, uint32_t kind, uint32_t amount)
{
    const uint32_t result = reinterpret_cast<uint32_t>(self->AddToTableB68AndB80(player, kind, amount));
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4BA300: thunk to CStatistic::PlayerSumAt430 (thiscall, ret 4) */
uint32_t CC_THISCALL S4R_CStatistic_PlayerSumAt430(game::statistics::CStatistic *self, uint32_t player)
{
    const uint32_t result = self->PlayerSumAt430(player);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4BA330: thunk to CStatistic::PlayerSumAt57C (thiscall, ret 4) */
uint32_t CC_THISCALL S4R_CStatistic_PlayerSumAt57C(game::statistics::CStatistic *self, uint32_t player)
{
    const uint32_t result = self->PlayerSumAt57C(player);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4B8FD0 (thiscall, two stack arguments: the player and the slot; ret 8): the dword at +0xAB8 + 4 * slot of the player's block */
uint32_t game::statistics::CStatistic::PlayerSlotWordAB8(uint32_t player, uint32_t slot)
{
    return *reinterpret_cast<const uint32_t *>(reinterpret_cast<const uint8_t *>(this) + player * 0x1128u + 0xAB8u + 4u * slot);
}

/* 0x4B9260 (thiscall, one stack argument: the player; ret 4): the kinds 0..66 whose class byte (0x72E0B4 + kind) is 1 to 6 add their
   dword PlayerSlotWord114 (player, kind); the sum wraps as the original's add does */
uint32_t game::statistics::CStatistic::PlayerSumSlotWord114Classes1To6(uint32_t player)
{
    const uint8_t *const classes = game::simulation::TypeByteTable::Entries();
    uint32_t sum = 0;
    for (uint32_t kind = 0; kind < 0x43u; ++kind) {
        const uint8_t cls = classes[kind];
        if (cls >= 1u && cls <= 6u)
            sum += PlayerSlotWord114(player, kind);
    }
    return sum;
}

/* 0x4BA1C0 (thiscall, one stack argument: the player; ret 4): the dwords +0x6CC, +0x6D0 and +0x6D4 of the player's block, summed */
uint32_t game::statistics::CStatistic::PlayerSumAt6CC(uint32_t player)
{
    /* the block offsets +0x6D0, +0x6D4 and +0x6CC are kindCounters[47], [48] and [46] of the record */
    return players[player].kindCounters[47] + players[player].kindCounters[48] + players[player].kindCounters[46];
}

/* 0x4BA1F0 (thiscall, one stack argument: the player; ret 4): the dwords +0xB0C, +0xB3C, +0xAF4 and +0xAE0 of the player's block, summed */
uint32_t game::statistics::CStatistic::PlayerSumAtAE0(uint32_t player)
{
    const uint8_t *const rec = reinterpret_cast<const uint8_t *>(this) + 0x1128u * player;
    return *reinterpret_cast<const uint32_t *>(rec + 0xB0Cu) + *reinterpret_cast<const uint32_t *>(rec + 0xB3Cu)
           + *reinterpret_cast<const uint32_t *>(rec + 0xAF4u) + *reinterpret_cast<const uint32_t *>(rec + 0xAE0u);
}

/* 0x4BA230 (thiscall, one stack argument: the player; ret 4): the dwords +0xAE4, +0xB18 and +0xADC of the player's block, summed */
uint32_t game::statistics::CStatistic::PlayerSumAtADC(uint32_t player)
{
    const uint8_t *const rec = reinterpret_cast<const uint8_t *>(this) + 0x1128u * player;
    return *reinterpret_cast<const uint32_t *>(rec + 0xAE4u) + *reinterpret_cast<const uint32_t *>(rec + 0xB18u)
           + *reinterpret_cast<const uint32_t *>(rec + 0xADCu);
}

/* 0x4B9F50 (thiscall, no arguments; ret 0): the first pass of ResetAll. See the header for the layout. The count is read once; the
   share is 0x300 / (count + 4), signed, and is stored unless the player's race (CPlayerInfo +4) is 3, which stores 0x100. */
void game::statistics::CStatistic::SetPlayerShares()
{
    const int32_t count = game::CPlayerManager::NumPlayers();
    if (count <= 0)
        return;
    const int32_t share = 0x300 / (count + 4);
    for (int32_t player = 1; player <= count; ++player) {
        StatisticPlayerRecord &rec = players[player];
        const int32_t race = game::CPlayerManager::Info(player).race;
        AsInt(rec.strengthBase) = (game::IsRace(race, game::RaceKind::DarkTribe)) ? 0x100 : share;
        S4R_PlayerStat_Update(reinterpret_cast<char *>(&rec), player);
    }
}

namespace {
/* the coded dword of a player's slot in the table at 0x7D1B98 (index slot + 36 * player) */
const uint32_t &CodedSlotWordAt(uint32_t player, uint32_t slot) { return *reinterpret_cast<const uint32_t *>(reinterpret_cast<const uint8_t *>(&::game::CPlayerManager::GameData(static_cast<int>(player)).keyBlock) + 0x30 + 4u * slot); }
} /* namespace */

/* 0x4B7360 (cdecl, two arguments: the player and the slot; ret 0; static): see the header. Players outside 1..count and slots of 8 and up
   give 0; the slot's coded dword is XORed with 0xBDBDBE07 - slot * 0x38567497. */
uint32_t game::statistics::CStatistic::CodedSlotWordTable(uint32_t player, uint32_t slot)
{
    if (player - 1u >= static_cast<uint32_t>(game::CPlayerManager::NumPlayers()) || slot >= 8u)
        return 0;
    const uint32_t word = CodedSlotWordAt(player, slot);
    return (0xBDBDBE07u - slot * 0x38567497u) ^ word;
}

/* 0x4B8FD0: thunk to CStatistic::PlayerSlotWordAB8 (thiscall, ret 8) */
uint32_t CC_THISCALL S4R_CStatistic_PlayerSlotWordAB8(game::statistics::CStatistic *self, uint32_t player, uint32_t slot)
{
    const uint32_t result = self->PlayerSlotWordAB8(player, slot);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4B9260: thunk to CStatistic::PlayerSumSlotWord114Classes1To6 (thiscall, ret 4) */
uint32_t CC_THISCALL S4R_CStatistic_PlayerSumSlotWord114Classes1To6(game::statistics::CStatistic *self, uint32_t player)
{
    const uint32_t result = self->PlayerSumSlotWord114Classes1To6(player);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4BA1C0: thunk to CStatistic::PlayerSumAt6CC (thiscall, ret 4) */
uint32_t CC_THISCALL S4R_CStatistic_PlayerSumAt6CC(game::statistics::CStatistic *self, uint32_t player)
{
    const uint32_t result = self->PlayerSumAt6CC(player);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4BA1F0: thunk to CStatistic::PlayerSumAtAE0 (thiscall, ret 4) */
uint32_t CC_THISCALL S4R_CStatistic_PlayerSumAtAE0(game::statistics::CStatistic *self, uint32_t player)
{
    const uint32_t result = self->PlayerSumAtAE0(player);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4BA230: thunk to CStatistic::PlayerSumAtADC (thiscall, ret 4) */
uint32_t CC_THISCALL S4R_CStatistic_PlayerSumAtADC(game::statistics::CStatistic *self, uint32_t player)
{
    const uint32_t result = self->PlayerSumAtADC(player);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4B9F50: thunk to CStatistic::SetPlayerShares (thiscall, ret 0) */
void CC_THISCALL S4R_CStatistic_SetPlayerShares(game::statistics::CStatistic *self)
{
    self->SetPlayerShares();
    S4R_NO_TAIL_JUMP();
}

/* 0x4B7360: thunk to CStatistic::CodedSlotWordTable (cdecl, ret 0) */
uint32_t CC_CDECL S4R_CStatistic_CodedSlotWordTable(uint32_t player, uint32_t slot)
{
    const uint32_t result = game::statistics::CStatistic::CodedSlotWordTable(player, slot);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4B9A20: thunk to CStatistic::PlayerKind24ByAttackerTotal (thiscall, ret 4) */
uint32_t CC_THISCALL S4R_CStatistic_Kind24ByAttackerTotal(game::statistics::CStatistic *self, uint32_t player)
{
    const uint32_t result = self->PlayerKind24ByAttackerTotal(player);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4B9AC0: thunk to CStatistic::PlayerKind24ByOwnerTotal (thiscall, ret 4) */
uint32_t CC_THISCALL S4R_CStatistic_Kind24ByOwnerTotal(game::statistics::CStatistic *self, uint32_t player)
{
    const uint32_t result = self->PlayerKind24ByOwnerTotal(player);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4B9B00: thunk to CStatistic::PlayerStrengthBase (thiscall, ret 4) */
uint32_t CC_THISCALL S4R_CStatistic_StrengthBase(game::statistics::CStatistic *self, uint32_t player)
{
    const uint32_t result = self->PlayerStrengthBase(player);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4B9B40: thunk to CStatistic::PlayerStrengthBaseAfterLand (thiscall, ret 4) */
uint32_t CC_THISCALL S4R_CStatistic_StrengthBaseAfterLand(game::statistics::CStatistic *self, uint32_t player)
{
    const uint32_t result = self->PlayerStrengthBaseAfterLand(player);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4B9B20: thunk to CStatistic::PlayerMaxDisplayStrength (thiscall, ret 4) */
uint32_t CC_THISCALL S4R_CStatistic_MaxDisplayStrength(game::statistics::CStatistic *self, uint32_t player)
{
    const uint32_t result = self->PlayerMaxDisplayStrength(player);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4B9B90: thunk to CStatistic::PlayerWord1068 (thiscall, ret 4) */
uint32_t CC_THISCALL S4R_CStatistic_PlayerWord1068(game::statistics::CStatistic *self, uint32_t player)
{
    const uint32_t result = self->PlayerWord1068(player);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4BA070: two values per player from S4R_PlayerMana / S4R_StatValueB */
void CC_THISCALL S4R_Statistic_UpdateValues(char *self)
{
    int n = game::CPlayerManager::NumPlayers();
    for (int p = 1; p <= n; p++) {
        int *v = (int *)((char *)self + 0x218C + 0x1128 * (p - 1));
        v[0]   = S4R_PlayerMana(p);
        v[1]   = S4R_StatValueB(p);
    }
}

/* 0x4b9ce0: the statistic of player p (1-based) in the record at `rec` (this = the record of p, at base + 4 + 0x1128 * p).
   The value is +0x1124 when that is positive, 0x100 when +0xBA0 is 0x100, otherwise a weighted sum of the record's values
   (over StatDivisor()), the player's +0xBA0, and 30 times the least of 12 building counts, clamped in steps. The value is
   then scaled in the game type 3, and the record keeps the maxima of +0x1070 and +0x1074. */
void CC_THISCALL S4R_PlayerStat_Update(char *rec, int player)
{
    StatisticPlayerRecord &r = *reinterpret_cast<StatisticPlayerRecord *>(rec);
    int v;
    if (AsInt(r.forcedStrength) >= 1) {
        v = AsInt(r.forcedStrength);
    } else if (AsInt(r.strengthBase) == 0x100) {
        v = 0x100;
    } else {
        int  s1   = AsInt(r.sumW2) + AsInt(r.sumW4) * 2 + AsInt(r.sumW3);
        int  kind = game::CPlayerManager::Info(player).type;
        bool isAi = CGameSettings::Current() && (kind == 2 || kind == 3) &&
                    game::ai::CAIMain::Current()->IsActive() && game::ai::CAIMain::AiPlayerValue(player) >= 2;
        int c = isAi ? s1 : (AsInt(r.flaggedSumW2) + AsInt(r.flaggedSumW4) * 2 + AsInt(r.flaggedSumW3)) * 2;

        int div  = CStatistic::StatDivisor() > 0 ? CStatistic::StatDivisor() : 1000;
        int least = S4R_CBuildingLists_CountOf(&CBuildingLists::Instance(), player, 0x40, 1);
        for (int k = 0x41; k <= 0x4B; k++) {
            int b = S4R_CBuildingLists_CountOf(&CBuildingLists::Instance(), player, k, 1);
            if (b < least)
                least = b;
        }
        v = ((s1 + c) * 0x100 + 0x7F) / div + AsInt(r.strengthBase) + least * 0x1E;

        if (v > 0x80) {
            int t = (v - 0x80) / 2;
            v     = t + 0x80;
            if (v > 0x100) {
                int t2 = (t - 0x80) / 2;
                v      = t2 + 0x100;
                if (v > 0x140) {
                    v = (t2 - 0x40) / 2 + 0x140;
                    if (v > 0x180)
                        v = 0x180;
                }
            }
        }
    }

    char *gt = (char *)CGameType::Current();
    if (gt && *(int *)(gt + 0x50) == 3)
        v = (v < 4) ? 1 : (v + ((v >> 31) & 3)) >> 2;

    AsInt(r.fightingStrength) = v;
    AsInt(r.displayStrength) = (v < 0x101) ? 0x100 : (v - 0x100) / 2 + 0x100;
    if (AsInt(r.maxDisplayStrength) <= AsInt(r.displayStrength))
        AsInt(r.maxDisplayStrength) = AsInt(r.displayStrength);
    if (AsInt(r.maxStrength) <= v)
        AsInt(r.maxStrength) = v;
}

/* 0x4BA040: the per-player statistics */
void CC_THISCALL S4R_Statistic_UpdatePlayers(char *self)
{
    int n = game::CPlayerManager::NumPlayers();
    for (int p = 1; p <= n; p++)
        S4R_PlayerStat_Update(reinterpret_cast<char *>(&reinterpret_cast<CStatistic *>(self)->players[p]), p);
}

/* 0x4B9BD0: CStatistic::SetFightingStrength (thiscall, two stack arguments; ret 8). The player is checked (1..8, else
   nothing happens); a positive value is scaled as value * 256 / 100 (the 32-bit product, divided with sign), raised to
   the record's +0xBA0 when it is below it, and capped at 0x180 otherwise. The value is stored at +0x1124 and the
   player's statistic is updated. */
void CStatistic::SetFightingStrength(int player, int value)
{
    if (player < 1 || player >= 9)
        return;
    char *rec = reinterpret_cast<char *>(&players[player]);
    int   v   = 0;
    if (value > 0) {
        v = (int)((uint32_t)value << 8) / 100;
        int minimum = AsInt(players[player].strengthBase);
        if (v >= minimum) {
            if (v > 0x180)
                v = 0x180;
        } else {
            v = minimum;
        }
    }
    AsInt(players[player].forcedStrength) = v;
    S4R_PlayerStat_Update(rec, player);
}

/* the fighting strength of a player: the +0xBC0 of the record (players 1..8; the caller checks the player) */
int CStatistic::PlayerFightingStrength(int player)
{
    return AsInt(players[player].fightingStrength);
}

/* 0x4B9BD0: thunk to CStatistic::SetFightingStrength (thiscall, ret 8) */
void CC_THISCALL S4R_CStatistic_SetFightingStrength(game::statistics::CStatistic *self, int player, int value)
{
    self->SetFightingStrength(player, value);
}

/* 0x4B8D40 (thiscall, ret 0): Reset, then the passes at 0x4B9F50 (SetPlayerShares) and 0x4BA040 (UpdatePlayers), on this */
void game::statistics::CStatistic::ResetAll()
{
    Reset();
    SetPlayerShares();
    S4R_Statistic_UpdatePlayers(reinterpret_cast<char *>(this));
}

/* 0x4B9560 (thiscall, ret 8): the dword at +0x764 + 4 * kind of the player's block; the index is kind + 0x44A * player */
uint32_t game::statistics::CStatistic::PlayerKindWord764(uint32_t player, uint32_t kind)
{
    return *reinterpret_cast<const uint32_t *>(reinterpret_cast<const uint8_t *>(this) + player * 0x1128u + 0x764u + 4u * kind);
}

/* 0x4B9470 (thiscall, ret 8): the dword at +0x614 + 4 * kind of the player's block */
uint32_t game::statistics::CStatistic::PlayerKindWord614(uint32_t player, uint32_t kind)
{
    return *reinterpret_cast<const uint32_t *>(reinterpret_cast<const uint8_t *>(this) + player * 0x1128u + 0x614u + 4u * kind);
}

/* 0x4B91F0 (thiscall, ret 8): the dword at +0x114 + 4 * slot of the player's block */
uint32_t game::statistics::CStatistic::PlayerSlotWord114(uint32_t player, uint32_t slot)
{
    return *reinterpret_cast<const uint32_t *>(reinterpret_cast<const uint8_t *>(this) + player * 0x1128u + 0x114u + 4u * slot);
}

/* 0x4B97D0 (thiscall, ret 8): the dword at +0xB84 + 4 * slot of the player's block */
uint32_t game::statistics::CStatistic::PlayerSlotWordB84(uint32_t player, uint32_t slot)
{
    return *reinterpret_cast<const uint32_t *>(reinterpret_cast<const uint8_t *>(this) + player * 0x1128u + 0xB84u + 4u * slot);
}

/* 0x4B8D40: thunk to CStatistic::ResetAll (thiscall, ret 0) */
void CC_THISCALL S4R_CStatistic_ResetAll(game::statistics::CStatistic *self)
{
    self->ResetAll();
    S4R_NO_TAIL_JUMP();
}

/* 0x4B9560: thunk to CStatistic::PlayerKindWord764 (thiscall, ret 8) */
uint32_t CC_THISCALL S4R_CStatistic_PlayerKindWord764(game::statistics::CStatistic *self, uint32_t player, uint32_t kind)
{
    const uint32_t result = self->PlayerKindWord764(player, kind);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4B9470: thunk to CStatistic::PlayerKindWord614 (thiscall, ret 8) */
uint32_t CC_THISCALL S4R_CStatistic_PlayerKindWord614(game::statistics::CStatistic *self, uint32_t player, uint32_t kind)
{
    const uint32_t result = self->PlayerKindWord614(player, kind);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4B91F0: thunk to CStatistic::PlayerSlotWord114 (thiscall, ret 8) */
uint32_t CC_THISCALL S4R_CStatistic_PlayerSlotWord114(game::statistics::CStatistic *self, uint32_t player, uint32_t slot)
{
    const uint32_t result = self->PlayerSlotWord114(player, slot);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4B97D0: thunk to CStatistic::PlayerSlotWordB84 (thiscall, ret 8) */
uint32_t CC_THISCALL S4R_CStatistic_PlayerSlotWordB84(game::statistics::CStatistic *self, uint32_t player, uint32_t slot)
{
    const uint32_t result = self->PlayerSlotWordB84(player, slot);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4BA120: CStatistic::Update; once in a game, when the settings' +0x2C0 is positive, the 0xAC bytes
   at +0xA08 of each of the 9 records are copied to +0x107C */
void CC_THISCALL S4R_Statistic_Update(char *self)
{
    S4R_Statistic_UpdateLand(self);
    S4R_Statistic_UpdateValues(self);
    S4R_Statistic_UpdatePlayers(self);
    if (CGameSettings::Current()->m_2c0 > 0 && !CStatistic::StartValuesCopiedFlag()) {
        CStatistic::StartValuesCopiedFlag() = 1;
        for (int i = 0; i < 9; i++)
            memcpy(reinterpret_cast<CStatistic *>(self)->players[i].startKindCount,
                   reinterpret_cast<CStatistic *>(self)->players[i].kindCount, sizeof reinterpret_cast<CStatistic *>(self)->players[i].kindCount);
    }
}

/* 0x4B9330: see the header. The counts are the ones S4R_Add4B92C0 (0x4B92C0) adds to. */
void game::statistics::CStatistic::RemoveOfKind(int player, int kind, int amount)
{
    StatisticKindBlock *const blocks = reinterpret_cast<StatisticKindBlock *>(this);
    blocks[player].total610 -= amount;
    blocks[player].byKind[kind] -= amount;
    const uint32_t race = static_cast<uint32_t>(game::CPlayerManager::Info(player).race);
    AddWeightedAmount(static_cast<uint32_t>(player), race, static_cast<uint32_t>(kind), -amount);
}

void CC_THISCALL S4R_CStatistic_RemoveOfKind(game::statistics::CStatistic *self, int player, int kind, int amount)
{
    self->RemoveOfKind(player, kind, amount);
    S4R_NO_TAIL_JUMP();
}

/* 0x4B9C50 (thiscall on the player's block, five stack arguments: the player, w3, w2, w4 and the flag; ret 0x14). The block is
   passed as ecx: this + 4 + 0x1128 * player. The sums: +0xBA4 += w3, +0xBA8 += w2, +0xBAC += w4, +0xBC4 += w3 + w2 + w4. The flag
   is tested as a byte (test bl, bl); when it is set, +0xBB0 += w3, +0xBB4 += w2 and +0xBB8 += w4. Then 0x4B9CE0 (the rebuilt
   S4R_PlayerStat_Update) runs for the player. Its eax is the eax the original leaves: that function loads the dword at +0x1074
   first and stores the maximum back after it, and nothing before that load writes +0x1074, so the value is read before the
   update and returned. No EH frame. */
uint32_t game::statistics::CStatistic::AddToPlayerSums(char *rec, uint32_t player, uint32_t w3, uint32_t w2, uint32_t w4,
                                                       uint32_t flag)
{
    const uint32_t total = w3 + w2 + w4;
    StatisticPlayerRecord &r = *reinterpret_cast<StatisticPlayerRecord *>(rec);
    r.sumW3 += w3;
    r.sumW2 += w2;
    r.sumW4 += w4;
    r.sumTotal += total;
    if (static_cast<uint8_t>(flag) != 0) {
        r.flaggedSumW3 += w3;
        r.flaggedSumW2 += w2;
        r.flaggedSumW4 += w4;
    }
    const uint32_t before = r.maxStrength;
    S4R_PlayerStat_Update(rec, static_cast<int>(player));
    return before;
}

uint32_t CC_THISCALL S4R_CStatistic_AddToPlayerSums(char *rec, uint32_t player, uint32_t w3, uint32_t w2, uint32_t w4, uint32_t flag)
{
    const uint32_t result = game::statistics::CStatistic::AddToPlayerSums(rec, player, w3, w2, w4, flag);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4B9FC0 (thiscall, four stack arguments: the player, the race, the kind and the amount; ret 0x10). The record is
   0x68CFB0 + 848 * (kind + 83 * race) (the building-type table). Its signed bytes +2, +3 and +4 each times the amount go to the
   player's sums through AddToPlayerSums (0x4B9C50), with the flag 1 for a kind from 0x40 to 0x4B (signed compares) and 0
   otherwise. The call is the last thing 0x4B9FC0 does, so its eax is the eax of 0x4B9C50 (see AddToPlayerSums). */
uint32_t game::statistics::CStatistic::AddWeightedAmount(uint32_t player, uint32_t race, uint32_t kind, int32_t amount)
{
    const uint8_t *entry = game::roles::buildings::BuildingTypeEntry(kind + 83u * race);
    const uint32_t flag = (static_cast<int32_t>(kind) >= 0x40 && static_cast<int32_t>(kind) <= 0x4B) ? 1u : 0u;
    const uint32_t value = static_cast<uint32_t>(amount);
    const uint32_t weight2 = static_cast<uint32_t>(static_cast<int8_t>(entry[2])) * value;
    const uint32_t weight3 = static_cast<uint32_t>(static_cast<int8_t>(entry[3])) * value;
    const uint32_t weight4 = static_cast<uint32_t>(static_cast<int8_t>(entry[4])) * value;

    char *block = reinterpret_cast<char *>(this) + 4u + 0x1128u * player;
    return AddToPlayerSums(block, player, weight3, weight2, weight4, flag);
}

uint32_t CC_THISCALL S4R_CStatistic_AddWeightedAmount(game::statistics::CStatistic *self, uint32_t player, uint32_t race,
                                                      uint32_t kind, int32_t amount)
{
    const uint32_t result = self->AddWeightedAmount(player, race, kind, amount);
    S4R_NO_TAIL_JUMP();
    return result;
}
