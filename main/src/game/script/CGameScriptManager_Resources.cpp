/*
 * CGameScriptManager_Resources.cpp - CGameScriptManager::StartResources (0x47DB80): the start resources of a game
 */
#include "s4.h"
#include "game/script/CGameScriptManager.hpp"
#include "game/script/ScriptLoader.hpp"

#define g_luaState        GAME_VAR(void *, 0x00A340E4) /* the current Lua state */
#define lua_pushnumber    ((void (CC_CDECL *)(double))0x005A3C00)
#define lua_getglobal    ((int (CC_CDECL *)(const char *))0x005A3870)
#define lua_isnil        ((int (CC_CDECL *)(int))0x005A3920)
#define lua_isfunction   ((int (CC_CDECL *)(int))0x005A3A30)
#define lua_callfunction ((int (CC_CDECL *)(int))0x005A35C0)
#define lua_doBuffer     ((int (CC_CDECL *)(const void *, unsigned, const char *))0x005A75A0)

namespace game::script {

/* 0x47db80 (ret 0x14): the script Script\Internal\StartResources.txt runs; then the four numbers are pushed (always),
   and for the level 1, 2 or 3 the global CreateStartResourcesFew / Medium / Many is called with them, when it is a
   function. Difference from the original: a file that cannot be read is not an exception here (the original's
   CStdScriptFile throws CBBFileException out of this function); the installed game always has the file.
   The random map start calls it with level 2 (Medium) and two players (checked in the game log). */
void CGameScriptManager::StartResources(int level, int a, int b, int c, int d)
{
    char *buf = NULL;
    unsigned size = 0;
    if (S4R_ReadScriptText("Script\\Internal\\StartResources.txt", &buf, &size)) {
        g_luaState = lua->L;
        if (buf && size)
            lua_doBuffer(buf, size, NULL);
    }

    int numbers[4] = {a, b, c, d};
    for (int i = 0; i < 4; i++) {
        g_luaState = lua->L;
        lua_pushnumber((double)numbers[i]);
    }

    const char *name = NULL;
    if (level == 1)
        name = "CreateStartResourcesFew";
    else if (level == 2)
        name = "CreateStartResourcesMedium";
    else if (level == 3)
        name = "CreateStartResourcesMany";
    if (name) {
        g_luaState = lua->L;
        if (!lua_isnil(lua_getglobal(name))) {
            g_luaState = lua->L;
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
void CC_THISCALL S4R_CGameScriptManager_StartResources(game::script::CGameScriptManager *self, int level, int a, int b, int c, int d)
{
    self->StartResources(level, a, b, c, d);
}
