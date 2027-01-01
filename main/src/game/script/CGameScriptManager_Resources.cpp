/*
 * CGameScriptManager_Resources.cpp - CGameScriptManager::StartResources (0x47DB80): the start resources of a game
 */
#include "msvc6.h"
#include "msvc6_heap.h"
#include "lua/LuaCore.hpp"
#include "game/script/CGameScriptManager.hpp"
#include "game/script/ScriptLoader.hpp"

#define lua_pushnumber    lua::PushNumber
#define lua_getglobal    lua::GetGlobal
#define lua_isnil        lua::IsNil
#define lua_isfunction   lua::IsFunction
#define lua_callfunction lua::CallFunction
#define lua_doBuffer     lua::DoBuffer

namespace game::script {

/* 0x47db80 (ret 0x14): the script Script\Internal\StartResources.txt runs; then the four numbers are pushed (always),
   and for the level 1, 2 or 3 the global CreateStartResourcesFew / Medium / Many is called with them, when it is a
   function. Difference from the original: a file that cannot be read is not an exception here (the original's
   CStdScriptFile throws CBBFileException out of this function); the installed game always has the file.
   The random map start calls it with level 2 (Medium) and two players (checked in the game log). */
void CGameScriptManager::StartResources(::game::StartResourceLevel level, int a, int b, int c, int d)
{
    char *buf = NULL;
    unsigned size = 0;
    if (S4R_ReadScriptText("Script\\Internal\\StartResources.txt", &buf, &size)) {
        lua->Select();
        if (buf && size)
            lua_doBuffer(buf, size, NULL);
    }

    int numbers[4] = {a, b, c, d};
    for (int i = 0; i < 4; i++) {
        lua->Select();
        lua_pushnumber((double)numbers[i]);
    }

    const char *name = NULL;
    if (level == ::game::StartResourceLevel::Few)
        name = "CreateStartResourcesFew";
    else if (level == ::game::StartResourceLevel::Medium)
        name = "CreateStartResourcesMedium";
    else if (level == ::game::StartResourceLevel::Many)
        name = "CreateStartResourcesMany";
    if (name) {
        lua->Select();
        if (!lua_isnil(lua_getglobal(name))) {
            lua->Select();
            int fn = lua_getglobal(name);
            if (lua_isfunction(fn))
                lua_callfunction(fn);
        }
    }

    /* the text stays alive during the call, as the original's file object does (it is deleted at the end) */
    if (buf)
        game_delete(buf);
}

}

/* hook entry point: thiscall, five arguments on the stack (ret 0x14) */
void CC_THISCALL S4R_CGameScriptManager_StartResources(game::script::CGameScriptManager *self, ::game::StartResourceLevel level, int a, int b, int c, int d)
{
    self->StartResources(level, a, b, c, d);
}
