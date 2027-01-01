/**
 * @file ScriptPlayerNatives.cpp
 * @brief two Lua script commands about the players (namespace game::script): "pfs" (0x482290) and "ActivateAI" (0x482300)
 * @details
 *   Both start like the other natives: the holder of the script manager (0x7792A0, +0x0C) is selected (0xA340E4), LuaCheckArg
 *   (0x47F840) checks argument 1, then lua_tonumber of the argument is truncated with _ftol (0x5B043E). The commands are Lua 3
 *   functions: results would have to be pushed, so the eax they leave is not read.
 *
 *   "pfs" 0x482290 (plain ret): after reading the number it only looks up the team table (0x8076DC by player, the highest
 *   player 0x8076D0) into its own stack slot, which is never read. Nothing observable comes from it, so the lookup is not ported.
 *   What the command was meant to do is not known.
 *
 *   "ActivateAI" 0x482300 (plain ret; also registered as "aion" and "activateai"): when the number is 1 to 8 (signed compare),
 *   CAIMain::Current() (0x65F01C) gets virtual slot 7 (0x1C) with the player, which is CAIMain::PlayerAdded (0x50B020, rebuilt).
 */

#include "msvc6.h"
#include "lua/LuaCore.hpp"
#include "game/script/CGameScriptManager.hpp"
#include "game/script/ScriptHelpers.hpp"
#include "game/script/ScriptPlayerNatives.hpp"
#include "game/script/SLuaHolder.hpp"
#include "game/ai/CAIMain.hpp"

#define lua_getparam   lua::Lua2C
#define lua_tonumber   lua::GetNumber

namespace game::script {

namespace {

/* the Lua holder of the script manager object at 0x7792A0 (its lua member, +0x0C) */
SLuaHolder *CurrentLuaHolder()
{
    return CGameScriptManager::OfGameRun()->lua;
}

/* _ftol (0x5B043E): truncation toward zero. The int32 cast is exact in range; outside it the low dword of the int64 is taken,
   as _ftol does (the int64 range is checked first, so the cast is always defined). */
int32_t TruncateLikeFtol(double value)
{
    if (value > -2147483648.0 && value < 2147483648.0) {
        return static_cast<int32_t>(value);
    }
    if (value > -9223372036854775808.0 && value < 9223372036854775808.0) {
        return static_cast<int32_t>(static_cast<int64_t>(value));
    }
    return static_cast<int32_t>(0x80000000u);
}

}

/* "pfs" 0x482290 (cdecl, plain ret, one Lua argument: a number): the argument is checked and read, nothing else happens */
void CC_CDECL S4R_LuaPfs(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    holder->Select();
    S4R_LuaCheckArg(holder, 1);
    lua_tonumber(lua_getparam(1));
}

/* 0x482300 (cdecl, plain ret, one Lua argument: a number). Players 1 to 8 are passed to the AI manager's PlayerAdded. */
void CC_CDECL S4R_LuaActivateAI(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    holder->Select();
    S4R_LuaCheckArg(holder, 1);
    const int32_t player = TruncateLikeFtol(lua_tonumber(lua_getparam(1)));
    if (player >= 1 && player <= 8) {
        game::ai::CAIMain::Current()->PlayerAdded(player);
    }
}

}
