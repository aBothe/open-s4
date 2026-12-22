/* game/CGameType.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CGAMETYPE_HPP
#define S4R_CGAMETYPE_HPP

#include "msvc6.h"
#include "util/CRandom.hpp"
#include "game/states/CStateGame.hpp"

/* CGameType.cpp */

/* The game's clock and type object (CGameType.cpp of the original; one at *0xA326C0, and CStateGame embeds
   a copy at +0x20). Only what the rebuilt code asks for is named. */
namespace game {
struct CGameType {
    static CGameType *&Current() { return GAME_VAR(CGameType *, 0x00A326C0); } /* the pointer at 0xA326C0 */
    /* the copy that the running game embeds at +0x20 (CStateGame at *0xA32A04; that pointer is NULL in the menus): the
       simulation draws from its generator */
    static CGameType &Running() { return *reinterpret_cast<CGameType *>(reinterpret_cast<uint8_t *>(game::states::game::CStateGame::Current()) + 0x20); }
    int     tick;            /* +0x00: the current tick */
    char    pad4[0x2C - 4];
    util::CRandom random;    /* +0x2C: the game's random generator (seed, then the number of draws) */
    char    pad34[0x3C - 0x34];
    int     type;            /* +0x3C: 3 = economy game (eco statistic), 4 = ... (no end statistic) */
    char    pad40[0x67 - 0x40];
    uint8_t flag67;          /* +0x67 */

    bool IsType4() { return type == 4; } /* 0x5839f0 */
    bool IsType3() { return type == 3; } /* 0x583a00 */
    bool Flag67() { return flag67 != 0; } /* 0x583a10 */

    /* one step of the random generator; returns the whole new seed */
    uint32_t NextRandom() { return random.Step(); }
};
static_assert(offsetof(CGameType, random) == 0x2C, "random");
static_assert(offsetof(CGameType, type) == 0x3C, "type");
}
bool CC_THISCALL S4R_CGameType_IsType4(game::CGameType *self);
bool CC_THISCALL S4R_CGameType_IsType3(game::CGameType *self);
bool CC_THISCALL S4R_CGameType_Flag67(game::CGameType *self);

#endif
