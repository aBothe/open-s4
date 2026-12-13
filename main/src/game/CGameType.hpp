/* game/CGameType.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CGAMETYPE_HPP
#define S4R_CGAMETYPE_HPP

#include "msvc6.h"

/* CGameType.cpp */

/* The game's clock and type object (CGameType.cpp of the original; one at *0xA326C0, and CStateGame embeds
   a copy at +0x20). Only what the rebuilt code asks for is named. */
namespace game {
struct CGameType {
    static CGameType *&Current() { return GAME_VAR(CGameType *, 0x00A326C0); } /* the pointer at 0xA326C0 */
    int     tick;            /* +0x00: the current tick */
    char    pad4[0x2C - 4];
    uint32_t randomSeed;     /* +0x2C: the seed of the game's random generator */
    uint32_t randomCounter;  /* +0x30: the number of draws */
    char    pad34[0x3C - 0x34];
    int     type;            /* +0x3C: 3 = economy game (eco statistic), 4 = ... (no end statistic) */
    char    pad40[0x67 - 0x40];
    uint8_t flag67;          /* +0x67 */

    bool IsType4() { return type == 4; } /* 0x5839f0 */
    bool IsType3() { return type == 3; } /* 0x583a00 */
    bool Flag67() { return flag67 != 0; } /* 0x583a10 */

    /* the random generator: the counter goes up, the seed becomes seed * 0x6C078965 + 1; returns the new seed */
    uint32_t NextRandom() { ++randomCounter; randomSeed = randomSeed * 0x6C078965u + 1; return randomSeed; }
};
static_assert(offsetof(CGameType, randomSeed) == 0x2C, "randomSeed");
static_assert(offsetof(CGameType, randomCounter) == 0x30, "randomCounter");
static_assert(offsetof(CGameType, type) == 0x3C, "type");
}
bool CC_THISCALL S4R_CGameType_IsType4(game::CGameType *self);
bool CC_THISCALL S4R_CGameType_IsType3(game::CGameType *self);
bool CC_THISCALL S4R_CGameType_Flag67(game::CGameType *self);

#endif
