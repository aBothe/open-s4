/* game/CEndStatistic.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CENDSTATISTIC_HPP
#define S4R_CENDSTATISTIC_HPP

#include "msvc6.h"
#include "game/statistics/CStatistic.hpp"
#include "game/statistics/StatisticSnapshot.hpp"

/* CEndStatistic.cpp */

/* CEndStatistic (RTTI name CEndStatistic): a CStatistic with the data the end statistic needs, kept after the
   game: the copy of the statistics, the map's name, the player names and their race / colour / team.
   One at 0x789C40 in the exe (g_statHistory). Index 0 of the player arrays is unused (players are 1..8). */
namespace game {
struct CEndStatistic : game::statistics::CStatistic {
    static CEndStatistic &Instance() { return *reinterpret_cast<CEndStatistic *>(s_storage); }
    /* 0x789C40 in the exe: the rebuild's own storage (engine/MovedGlobals.cpp), constructed by the start-up code through Construct() */
    alignas(8) static uint8_t s_storage[0x9B8C];
    /* the constructor: the base's values zeroed, the name, the player arrays (Clear) */
    CEndStatistic();
    uint8_t     hasGameInfo;   /* +0x9A70: from the game type's +0x34 */
    int         gameInfo;      /* +0x9A74: the game type's +0x38 when hasGameInfo */
    msvc6::MsvcString  mapName;       /* +0x9A78 */
    msvc6::MsvcWString names[9];      /* +0x9A88 */
    int         numPlayers;    /* +0x9B18 */
    int         gameTime;      /* +0x9B1C: the tick of the game end */
    int         race[9];       /* +0x9B20: the player records' first dword (field names are guesses) */
    int         color[9];      /* +0x9B44: and their fifth (the record at 0x7D19B4 + 0x30 * player) */
    int         team[9];       /* +0x9B68 */

    CEndStatistic *Construct();              /* 0x4a4110: placement-new of the object at this; returns this */
    void           Destruct();               /* 0x4a4080 */
    void           Clear();                  /* 0x4a41a0 */
    void           MarkGameEnd();            /* 0x4a4290: remember the number of players (before Store) */
    /* 0x4a42a0: keep a game's statistics, by value (0x9A70 bytes, the snapshot is the CStatistic of the caller) */
    void           Store(game::statistics::StatisticSnapshot stats);
    const char    *MapName();                /* 0x4a45a0 */
    msvc6::MsvcWString   *PlayerName(msvc6::MsvcWString *out, int player); /* 0x4a45b0: a copy of names[player] */
    int            NumPlayers() { return numPlayers; }       /* 0x4a4700 */
    int            Race(int p) { return race[p]; }           /* 0x4a4710 */
    int            Color(int p) { return color[p]; }         /* 0x4a4720 */
    int            Team(int p) { return team[p]; }           /* 0x4a4730 */
    uint8_t        HasGameInfo() { return hasGameInfo; }     /* 0x4a4740 */
    int            GameInfo() { return gameInfo; }           /* 0x4a4750 */
    int            GameTime() { return gameTime; }           /* 0x4a4760 */
};

alignas(8) inline uint8_t CEndStatistic::s_storage[0x9B8C];
}

/* 0x4a4410: a copy of the name in the player record (0x7D19B4 + 0x30 * player + 0x14) */
msvc6::MsvcWString *CC_CDECL S4R_PlayerRecordName(msvc6::MsvcWString *out, int player);
/* 0x4a4550: std::char_traits<unsigned short>::move(dst, src, n) (inlined copies of it live elsewhere) */
void CC_CDECL S4R_WMove(uint16_t *dst, const uint16_t *src, unsigned n);

game::CEndStatistic *CC_THISCALL S4R_CEndStatistic_Construct(game::CEndStatistic *self);
void CC_THISCALL S4R_CEndStatistic_Destruct(game::CEndStatistic *self);
void CC_THISCALL S4R_CEndStatistic_Clear(game::CEndStatistic *self);
void CC_THISCALL S4R_CEndStatistic_MarkGameEnd(game::CEndStatistic *self);
void CC_THISCALL S4R_CEndStatistic_Store(game::CEndStatistic *self, game::statistics::StatisticSnapshot stats); /* ret 0x9A70 */
const char *CC_THISCALL S4R_CEndStatistic_MapName(game::CEndStatistic *self);
msvc6::MsvcWString *CC_THISCALL S4R_CEndStatistic_PlayerName(game::CEndStatistic *self, msvc6::MsvcWString *out, int player); /* ret 8 */
int CC_THISCALL S4R_CEndStatistic_NumPlayers(game::CEndStatistic *self);
int CC_THISCALL S4R_CEndStatistic_Race(game::CEndStatistic *self, int p);
int CC_THISCALL S4R_CEndStatistic_Color(game::CEndStatistic *self, int p);
int CC_THISCALL S4R_CEndStatistic_Team(game::CEndStatistic *self, int p);
uint8_t CC_THISCALL S4R_CEndStatistic_HasGameInfo(game::CEndStatistic *self);
int CC_THISCALL S4R_CEndStatistic_GameInfo(game::CEndStatistic *self);
int CC_THISCALL S4R_CEndStatistic_GameTime(game::CEndStatistic *self);


#endif
