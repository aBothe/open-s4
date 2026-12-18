/**
 * @file ScriptFightingStrength.cpp
 * @brief the fighting strength commands of the scripts (namespace game::script)
 * @details
 *   GetOffenceFightingStrength (0x4840A0) and SetFightingStrength (0x484960): the Lua commands that read and set a
 *   player's fighting strength (the one strength of the binary: there is no separate defence value). The get returns
 *   the record's value (CStatistic +0xBC0) as a percent, (value * 100) >> 8, 0 for a player that is not active.
 *   The set stores the value through CStatistic::SetFightingStrength (0x4B9BD0) when the player is active and the value
 *   is not 0. Bug of the original kept: the get returns the eax of its lua_pushnumber call, which is the Lua state
 *   pointer; the rebuild returns the same value.
 */

/*
 * ScriptFightingStrength.cpp - the Lua commands GetOffenceFightingStrength and SetFightingStrength. The script manager
 * (0x7792A0) gives the Lua holder (+0x0C); the Lua core (lua_*) stays original.
 */
#include "s4.h"
#include "game/CStatistic.hpp"
#include "game/script/CGameScriptManager.hpp"
#include "game/script/ScriptHelpers.hpp"
#include "game/script/SLuaHolder.hpp"

using game::simulation::CStatistic;

#define g_luaState          GAME_VAR(void *, 0x00A340E4)                  /* the current Lua state */
#define g_playerTeam(p)     GAME_VAR(int, 0x008076DC + 4 * (p))            /* the team of a player (0 when not active) */
#define lua_getparam        ((int (CC_CDECL *)(int))0x005A35A0)
#define lua_tonumber        ((double (CC_CDECL *)(int))0x005A3A50)
#define lua_pushnumber      ((void (CC_CDECL *)(double))0x005A3C00)

namespace game::script {

/* the Lua holder of the script manager object at 0x7792A0 (its lua member, +0x0C) */
static SLuaHolder *CurrentLuaHolder()
{
    return GAME_VAR(CGameScriptManager *, 0x007792A0)->lua;
}

/* 0x4840A0 (cdecl, no arguments; ret 0): GetOffenceFightingStrength(player). The percent of the player's strength;
   0 when the player is not 1..8 or not active. */
int CC_CDECL S4R_LuaGetOffenceFightingStrength(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    g_luaState = holder->L;
    S4R_LuaCheckArg(holder, 1);
    int player = (int)lua_tonumber(lua_getparam(1));

    int out = 0;
    if ((unsigned)(player - 1) <= 7 && g_playerTeam(player) > 0) {
        int value = CStatistic::Instance().PlayerFightingStrength(player);
        out       = (int)((uint32_t)value * 100u) >> 8;
    }
    lua_pushnumber((double)out);
    /* bug of the original kept: the original's eax after lua_pushnumber is the Lua state, and it returns that */
    return (int)(uintptr_t)g_luaState;
}

/* 0x484960 (cdecl, two arguments: the player and the value; ret 0): SetFightingStrength(player, value). Nothing happens
   for a player that is not 1..8 or not active, or for the value 0 (the original tests the value before the call). */
void CC_CDECL S4R_LuaSetFightingStrength(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    g_luaState = holder->L;
    S4R_LuaCheckArg(holder, 1);
    int player = (int)lua_tonumber(lua_getparam(1));

    g_luaState = holder->L;
    S4R_LuaCheckArg(holder, 2);
    int value = (int)lua_tonumber(lua_getparam(2));

    if ((unsigned)(player - 1) <= 7 && g_playerTeam(player) > 0 && value != 0)
        CStatistic::Instance().SetFightingStrength(player, value);
}

}
