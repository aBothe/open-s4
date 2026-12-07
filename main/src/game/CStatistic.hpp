/* game/CStatistic.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSTATISTIC_HPP
#define S4R_CSTATISTIC_HPP

#include "msvc6.h"

/* endstatistic.cpp */

/* CStatistic (RTTI, vtable 0x5D7D1C): the statistics of the running game, one at 0x795938. 0x9A70 bytes:
   the vtable, 0x269A dwords of values and one more dword. Its per-tick update is in gamerun.cpp
   (S4R_Statistic_*). */
struct CStatistic {
    const void *vtable;
    char        data[0x9A68]; /* +0x04 */
    int         tail;         /* +0x9A6C: kept apart from the values */

    CStatistic *Construct(); /* 0x4b8d00 */
    void        Reset();     /* 0x4b8d20: all values 0 */
    void        Assign(CStatistic *src); /* 0x4ba180: updates src first, then copies it */
    void        CopyStartValues();       /* 0x4ba860: once per run: the block at +0xA08 of each of the 9 player records (stride 0x1128) to +0x107C */
};

/* CEndStatistic (RTTI, vtable 0x5D70BC): a CStatistic with the data the end statistic needs, kept after the
   game: the copy of the statistics, the map's name, the player names and their race / colour / team.
   One at 0x789C40 (g_statHistory). Index 0 of the player arrays is unused (players are 1..8). */
struct CEndStatistic : CStatistic {
    uint8_t     hasGameInfo;   /* +0x9A70: from the game type's +0x34 */
    int         gameInfo;      /* +0x9A74: the game type's +0x38 when hasGameInfo */
    MsvcString  mapName;       /* +0x9A78 */
    MsvcWString names[9];      /* +0x9A88 */
    int         numPlayers;    /* +0x9B18 */
    int         gameTime;      /* +0x9B1C: the tick of the game end */
    int         race[9];       /* +0x9B20: the player records' first dword (field names are guesses) */
    int         color[9];      /* +0x9B44: and their fifth (the record at 0x7D19B4 + 0x30 * player) */
    int         team[9];       /* +0x9B68 */

    CEndStatistic *Construct();              /* 0x4a4110 */
    void           Destruct();               /* 0x4a4080 */
    void           Clear();                  /* 0x4a41a0 */
    void           MarkGameEnd();            /* 0x4a4290: remember the number of players (before Store) */
    void           Store(CStatistic stats);  /* 0x4a42a0: keep a game's statistics, by value (0x9A70 bytes) */
    const char    *MapName();                /* 0x4a45a0 */
    MsvcWString   *PlayerName(MsvcWString *out, int player); /* 0x4a45b0: a copy of names[player] */
    int            NumPlayers() { return numPlayers; }       /* 0x4a4700 */
    int            Race(int p) { return race[p]; }           /* 0x4a4710 */
    int            Color(int p) { return color[p]; }         /* 0x4a4720 */
    int            Team(int p) { return team[p]; }           /* 0x4a4730 */
    uint8_t        HasGameInfo() { return hasGameInfo; }     /* 0x4a4740 */
    int            GameInfo() { return gameInfo; }           /* 0x4a4750 */
    int            GameTime() { return gameTime; }           /* 0x4a4760 */
};

/* 0x4a4410: a copy of the name in the player record (0x7D19B4 + 0x30 * player + 0x14) */
MsvcWString *CC_CDECL S4R_PlayerRecordName(MsvcWString *out, int player);
/* 0x4a4550: std::char_traits<unsigned short>::move(dst, src, n) (inlined copies of it live elsewhere) */
void CC_CDECL S4R_WMove(uint16_t *dst, const uint16_t *src, unsigned n);

CStatistic *CC_THISCALL S4R_CStatistic_Construct(CStatistic *self);
void CC_THISCALL S4R_CStatistic_CopyStartValues(CStatistic *self);
void CC_THISCALL S4R_CStatistic_Reset(CStatistic *self);
void CC_THISCALL S4R_CStatistic_Assign(CStatistic *self, CStatistic *src);
CEndStatistic *CC_THISCALL S4R_CEndStatistic_Construct(CEndStatistic *self);
void CC_THISCALL S4R_CEndStatistic_Destruct(CEndStatistic *self);
void CC_THISCALL S4R_CEndStatistic_Clear(CEndStatistic *self);
void CC_THISCALL S4R_CEndStatistic_MarkGameEnd(CEndStatistic *self);
void CC_THISCALL S4R_CEndStatistic_Store(CEndStatistic *self, CStatistic stats); /* ret 0x9A70 */
const char *CC_THISCALL S4R_CEndStatistic_MapName(CEndStatistic *self);
MsvcWString *CC_THISCALL S4R_CEndStatistic_PlayerName(CEndStatistic *self, MsvcWString *out, int player); /* ret 8 */
int CC_THISCALL S4R_CEndStatistic_NumPlayers(CEndStatistic *self);
int CC_THISCALL S4R_CEndStatistic_Race(CEndStatistic *self, int p);
int CC_THISCALL S4R_CEndStatistic_Color(CEndStatistic *self, int p);
int CC_THISCALL S4R_CEndStatistic_Team(CEndStatistic *self, int p);
uint8_t CC_THISCALL S4R_CEndStatistic_HasGameInfo(CEndStatistic *self);
int CC_THISCALL S4R_CEndStatistic_GameInfo(CEndStatistic *self);
int CC_THISCALL S4R_CEndStatistic_GameTime(CEndStatistic *self);

#endif
