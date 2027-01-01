/**
 * @file ScriptTeamNatives.cpp
 * @brief one Lua script command about the teams (namespace game::script): 0x486680
 * @details
 *   The command selects the holder of the script manager (0x7792A0, +0x0C), checks argument 1 (LuaCheckArg, 0x47F840) and reads it
 *   (lua_tonumber, truncated by _ftol); then the same for argument 2. Argument 1 is then used for a lookup only when it is 1 to 8
 *   (unsigned compare): the team table entry (0x8076DC + 4 * player) is tested for above 0 and the result is stored in a stack byte.
 *   That byte and the value of argument 2 are never read afterwards, and the table read has no other effect, so the port does not
 *   repeat it. The original then pushes the number 0 (lua_pushnumber, 0x5A3C00) and returns with a plain ret. The eax that
 *   the push leaves at the ret is not reproduced (void native, as the other script commands of the port).
 *   Guess: the command was meant to test the team of a player; the rebuilt game cannot tell what the result was for.
 */

#include "msvc6.h"
#include "lua/LuaCore.hpp"
#include "game/script/CGameScriptManager.hpp"
#include "game/script/ScriptIntArgument.hpp"
#include "game/script/ScriptTeamNatives.hpp"
#include "game/script/SLuaHolder.hpp"

namespace game::script {

namespace {

/* the Lua holder of the script manager object at 0x7792A0 (its lua member, +0x0C) */
SLuaHolder *CurrentLuaHolder()
{
    return CGameScriptManager::OfGameRun()->lua;
}

}

/* 0x486680 (cdecl, plain ret, two Lua arguments): see the file header. The read of argument 2 is kept: it can raise the argument error. */
void CC_CDECL S4R_LuaTeamCheckPushZero(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    (void)ReadIntArgument(holder, 1);
    (void)ReadIntArgument(holder, 2);
    holder->Select();
    lua::PushNumber(0.0);
}

}
