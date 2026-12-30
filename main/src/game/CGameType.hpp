/* game/CGameType.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CGAMETYPE_HPP
#define S4R_CGAMETYPE_HPP

#include "msvc6.h"
#include "msvc6_string.h"
#include "util/CRandom.hpp"

/* CGameType.cpp */

/* The game's clock and type object (CGameType.cpp of the original; one at *0xA326C0, and CStateGame embeds
   a copy at +0x20). Only what the rebuilt code asks for is named. */
namespace game {
struct CGameType {
    static CGameType * &Current() { static CGameType *value{}; return value; } /* 0xA326C0: the pointer at 0xA326C0 */
    /* the copy that the running game embeds at +0x20 (CStateGame at *0xA32A04; that pointer is NULL in the menus): the
       simulation draws from its generator */
    static CGameType &Running(); /* defined in game/states/CStateGame.hpp */
    int     tick;            /* +0x00: the current tick */
    uint32_t engineTickCounter; /* +0x04: the engines get its address as the tick counter */
    int     mapSize;         /* +0x08 */
    int     mapWidth;        /* +0x0C */
    int     mapHeight;       /* +0x10 */
    int     viewX;           /* +0x14: the scroll offsets of the view */
    int     viewY;           /* +0x18 */
    int     zoom;            /* +0x1C: 16.16 fixed point, 0x180000 after the constructor */
    int     mouseX;          /* +0x20: the cursor position of the last mouse move, -1 after the constructor */
    int     mouseY;          /* +0x24 */
    uint8_t unknown28;       /* +0x28: 0 after the constructor */
    uint8_t unknown29[0x2C - 0x29];
    util::CRandom random;    /* +0x2C: the game's random generator (seed, then the number of draws) */
    uint8_t settingsFlag34;  /* +0x34: a copy of CGameSettings::m_2bc (the constructor's first read of the settings) */
    uint8_t unknown35[0x38 - 0x35];
    int     settingsInt38;   /* +0x38: a copy of CGameSettings::m_2c0 */
    int     type;            /* +0x3C: 3 = economy game (eco statistic), 4 = ... (no end statistic) */
    msvc6::MsvcString typeName; /* +0x40: logged as "GameType" */
    int     modeIndex;       /* +0x50: a copy of CGameSettings::m_30c; selects the name in modeName */
    msvc6::MsvcString modeName; /* +0x54: logged as "GameMode" */
    uint8_t notSinglePlayer; /* +0x64: 1 when CGameSettings::m_isSinglePlayer is 0 */
    uint8_t unknown65;       /* +0x65: 0 after the constructor */
    uint8_t unknown66;       /* +0x66: not written by the constructor */
    uint8_t isLadderGame;        /* +0x67: a copy of CGameSettings::isLadderGame (IsLadderGame, the ladder flag of the map load) */
    uint8_t settings2D4[7];  /* +0x68: the 7 bytes at CGameSettings::m_2d4 (m_2d4, m_2d8, m_2da) */

    /* 0x583830 (thiscall, no arguments, plain ret; eax = this): the constructor. Builds the clock from the current game
     * settings (CGameSettings::Current()) and the two name tables. See CGameType_Ctor.cpp. */
    CGameType *Construct();

    bool IsType4() { return type == 4; } /* 0x5839f0 */
    bool IsType3() { return type == 3; } /* 0x583a00 */
    bool Flag67() { return isLadderGame != 0; } /* 0x583a10 */

    /* 0x4C50F0 and 0x4C4FB0 (thiscall, the result string as the argument; ret 4; return it): copies of the two names */
    msvc6::MsvcString *CopyTypeName(msvc6::MsvcString *result) const;
    msvc6::MsvcString *CopyModeName(msvc6::MsvcString *result) const;
    /* 0x4C5250 (thiscall, no arguments; ret 0): the body of the destructor: releases the two names */
    void Destruct();

    /* one step of the random generator; returns the whole new seed */
    uint32_t NextRandom() { return random.Step(); }
};
static_assert(offsetof(CGameType, engineTickCounter) == 0x04, "engineTickCounter");
static_assert(offsetof(CGameType, mapWidth) == 0x0C, "mapWidth");
static_assert(offsetof(CGameType, zoom) == 0x1C, "zoom");
static_assert(offsetof(CGameType, mouseY) == 0x24, "mouseY");
static_assert(sizeof(CGameType) == 0x70, "CGameType");
static_assert(offsetof(CGameType, random) == 0x2C, "random");
static_assert(offsetof(CGameType, modeName) == 0x54, "modeName");
static_assert(offsetof(CGameType, type) == 0x3C, "type");
static_assert(offsetof(CGameType, settingsFlag34) == 0x34, "settingsFlag34");
static_assert(offsetof(CGameType, typeName) == 0x40, "typeName");
static_assert(offsetof(CGameType, modeIndex) == 0x50, "modeIndex");
static_assert(offsetof(CGameType, notSinglePlayer) == 0x64, "notSinglePlayer");
static_assert(offsetof(CGameType, isLadderGame) == 0x67, "isLadderGame");
static_assert(offsetof(CGameType, settings2D4) == 0x68, "settings2D4");
}
#include "game/states/CStateGame.hpp" /* for Running() */

game::CGameType *CC_THISCALL S4R_CGameType_Construct(game::CGameType *self); /* 0x583830 */
bool CC_THISCALL S4R_CGameType_IsType4(game::CGameType *self);
bool CC_THISCALL S4R_CGameType_IsType3(game::CGameType *self);
bool CC_THISCALL S4R_CGameType_Flag67(game::CGameType *self);

msvc6::MsvcString *CC_THISCALL S4R_CGameType_CopyTypeName(const game::CGameType *self, msvc6::MsvcString *result); /* 0x4C50F0 */
msvc6::MsvcString *CC_THISCALL S4R_CGameType_CopyModeName(const game::CGameType *self, msvc6::MsvcString *result); /* 0x4C4FB0 */
void CC_THISCALL S4R_CGameType_Destruct(game::CGameType *self); /* 0x4C5250 */

#endif
