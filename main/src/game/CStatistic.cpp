/*
 * CStatistic.cpp - CStatistic (the statistics of the running game, at 0x795938): construction, copy and the
 * update every game tick (0x4BA120 and its parts), with the per-player statistic (0x4B9CE0)
 */
#include "s4.h"
#include "game/CStatistic.hpp"
#include "game/CGameSettings.hpp"
#include "game/CGameType.hpp"
#include "game/CObjectLists.hpp"
using game::CGameSettings;
using game::CGameType;
using game::simulation::CObjectLists;
using game::simulation::CStatistic;

#define g_localPlayer GAME_VAR(int, 0x007D2080)
#define g_numPlayers  GAME_VAR(int, 0x007D207C)
#define g_playerTeam(p) GAME_VAR(int, 0x008076DC + 4 * (p))
#define g_pAI         GAME_VAR(void *, 0x0065F01C) /* virtual Update = slot 6 */
#define g_pTiling     GAME_VAR(void *, 0x005F916C) /* virtual Update = slot 2 */
#define g_ecoSectors  ((void *)0x00779890) /* CEcoSectorManager */
#define g_mapSize     GAME_VAR(int, 0x006829A8)
#define g_mapCells    GAME_VAR(uint32_t *, 0x006829A0) /* a dword per cell, low byte = height */
#define g_pMapVisibility GAME_VAR(void *, 0x0066063C)

static_assert(sizeof(CStatistic) == 0x9A70, "CStatistic layout");

/* ------------------------------------------------------------------------ */
/* CStatistic                                                                */
/* ------------------------------------------------------------------------ */

/* 0x4B8D00 */
CStatistic *CStatistic::Construct()
{
    vtable = (const void *)0x005D7D1C;
    Reset();
    return this;
}

/* 0x4B8D20 */
void CStatistic::Reset()
{
    __builtin_memset(data, 0, sizeof data);
    tail = 0;
}

/* 0x4BA180 (ret 4): the source is brought up to date first (CStatistic::Update, CGameRun.cpp) */
void CStatistic::Assign(CStatistic *src)
{
    S4R_Statistic_Update((char *)src);
    __builtin_memcpy(data, src->data, sizeof data);
    tail = src->tail;
}

/* 0x4BA860 */
#define g_startValuesCopied GAME_VAR(uint8_t, 0x0079F3C4)
void CStatistic::CopyStartValues()
{
    if (g_startValuesCopied)
        return;
    g_startValuesCopied = 1;
    for (int p = 0; p < 9; p++) {
        char *dst = (char *)this + 0x107C + p * 0x1128;
        __builtin_memcpy(dst, dst - 0x674, 0x2B * 4);
    }
}
void CC_THISCALL S4R_CStatistic_CopyStartValues(CStatistic *self) { self->CopyStartValues(); }

CStatistic *CC_THISCALL S4R_CStatistic_Construct(CStatistic *self) { return self->Construct(); }
void CC_THISCALL S4R_CStatistic_Reset(CStatistic *self) { self->Reset(); }
void CC_THISCALL S4R_CStatistic_Assign(CStatistic *self, CStatistic *src) { self->Assign(src); }

/* ------------------------------------------------------------------------ */
/* 0x4BA120: CStatistic, per tick                                            */
/* ------------------------------------------------------------------------ */

/* a record of 0x1128 bytes per player p at this + 4 + 0x1128 * p (player 0 unused) */
#define g_statSnapshotDone  GAME_VAR(uint8_t, 0x0079F3C4)

/* 0x4BA0B0: land share in percent (the tiling's area of the player * 100 / all land), and its maximum */
void CC_THISCALL S4R_Statistic_UpdateLand(char *self)
{
    int n = g_numPlayers;
    for (int p = 1; p <= n; p++) {
        int *share = (int *)((char *)self + 0x1CC8 + 0x1128 * (p - 1));
        int *best  = (int *)((char *)self + 0x2198 + 0x1128 * (p - 1));
        *share     = ((int (CC_THISCALL *)(void *, int))VFUNC(g_pTiling, 15))(g_pTiling, p);
        int total  = ((int (CC_THISCALL *)(void *))VFUNC(g_pTiling, 13))(g_pTiling);
        int v      = *share * 100 / total;
        *share     = v;
        *best      = *best > v ? *best : v;
    }
}

/* 0x4b72f0: the first coded value of player p (no range check, as the original): the word at 0x7D1B6C + 0x90 * p,
   XOR 0x27356334 */
int CC_CDECL S4R_StatValueA(int player)
{
    return (int)(*(const uint32_t *)((uintptr_t)0x007D1B6C + 0x90u * (unsigned)player) ^ 0x27356334u);
}

/* 0x4b74d0: the second coded value of player p, 0 when p is not in 1..count: the word at 0x7D1B70 + 0x90 * p,
   XOR 0x17A65B3C */
int CC_CDECL S4R_StatValueB(int player)
{
    if ((unsigned)(player - 1) >= (unsigned)g_numPlayers)
        return 0;
    return (int)(*(const uint32_t *)((uintptr_t)0x007D1B70 + 0x90u * (unsigned)player) ^ 0x17A65B3Cu);
}

/* 0x4BA070: two values per player from S4R_StatValueA / S4R_StatValueB */
void CC_THISCALL S4R_Statistic_UpdateValues(char *self)
{
    int n = g_numPlayers;
    for (int p = 1; p <= n; p++) {
        int *v = (int *)((char *)self + 0x218C + 0x1128 * (p - 1));
        v[0]   = S4R_StatValueA(p);
        v[1]   = S4R_StatValueB(p);
    }
}

/* the record fields of the statistic of a player: STAT_I(record, offset) */
#define STAT_I(rec, off)  (*(int *)((rec) + (off)))
#define FUN_00507950_AiPlayerValue ((int (CC_CDECL *)(int))0x00507950)  /* the first value of an AI player (0 if none) */
#define FUN_004261d0_BuildingsPair ((int (CC_THISCALL *)(void *, int, int, int))0x004261D0) /* a = player, b = index, c = 0 first dword, 1 second, 2 sum */
#define BUILDINGS_OBJ     (&CObjectLists::Instance())
#define g_statDivisor     GAME_VAR(int, 0x0079F3B0) /* the divisor of the statistic (1000 when not positive) */

/* 0x4b9ce0: the statistic of player p (1-based) in the record at `rec` (this = the record of p, at base + 4 + 0x1128 * p).
   The value is +0x1124 when that is positive, 0x100 when +0xBA0 is 0x100, otherwise a weighted sum of the record's values
   (over g_statDivisor), the player's +0xBA0, and 30 times the least of 12 building counts, clamped in steps. The value is
   then scaled in the game type 3, and the record keeps the maxima of +0x1070 and +0x1074. */
void CC_THISCALL S4R_PlayerStat_Update(char *rec, int player)
{
    int v;
    if (STAT_I(rec, 0x1124) >= 1) {
        v = STAT_I(rec, 0x1124);
    } else if (STAT_I(rec, 0xBA0) == 0x100) {
        v = 0x100;
    } else {
        int  s1   = STAT_I(rec, 0xBA8) + STAT_I(rec, 0xBAC) * 2 + STAT_I(rec, 0xBA4);
        int  kind = *(int *)(0x007D19D8 + 0x30 * player);
        bool isAi = CGameSettings::Current() && (kind == 2 || kind == 3) &&
                    ((char (CC_THISCALL *)(void *))VFUNC(g_pAI, 4))(g_pAI) && FUN_00507950_AiPlayerValue(player) >= 2;
        int c = isAi ? s1 : (STAT_I(rec, 0xBB4) + STAT_I(rec, 0xBB8) * 2 + STAT_I(rec, 0xBB0)) * 2;

        int div  = g_statDivisor > 0 ? g_statDivisor : 1000;
        int least = FUN_004261d0_BuildingsPair(BUILDINGS_OBJ, player, 0x40, 1);
        for (int k = 0x41; k <= 0x4B; k++) {
            int b = FUN_004261d0_BuildingsPair(BUILDINGS_OBJ, player, k, 1);
            if (b < least)
                least = b;
        }
        v = ((s1 + c) * 0x100 + 0x7F) / div + STAT_I(rec, 0xBA0) + least * 0x1E;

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

    STAT_I(rec, 0xBC0) = v;
    STAT_I(rec, 0xBBC) = (v < 0x101) ? 0x100 : (v - 0x100) / 2 + 0x100;
    if (STAT_I(rec, 0x1070) <= STAT_I(rec, 0xBBC))
        STAT_I(rec, 0x1070) = STAT_I(rec, 0xBBC);
    if (STAT_I(rec, 0x1074) <= v)
        STAT_I(rec, 0x1074) = v;
}

/* 0x4BA040: the per-player statistics */
void CC_THISCALL S4R_Statistic_UpdatePlayers(char *self)
{
    int n = g_numPlayers;
    for (int p = 1; p <= n; p++)
        S4R_PlayerStat_Update((char *)self + 0x112C + 0x1128 * (p - 1), p);
}

/* 0x4BA120: CStatistic::Update; once in a game, when the settings' +0x2C0 is positive, the 0xAC bytes
   at +0xA08 of each of the 9 records are copied to +0x107C */
void CC_THISCALL S4R_Statistic_Update(char *self)
{
    S4R_Statistic_UpdateLand(self);
    S4R_Statistic_UpdateValues(self);
    S4R_Statistic_UpdatePlayers(self);
    if (CGameSettings::Current()->m_2c0 > 0 && !g_statSnapshotDone) {
        g_statSnapshotDone = 1;
        for (int i = 0; i < 9; i++)
            memcpy((char *)self + 0x107C + 0x1128 * i, (char *)self + 0xA08 + 0x1128 * i, 0x2B * 4);
    }
}

