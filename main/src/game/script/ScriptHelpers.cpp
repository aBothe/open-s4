/**
 * @file ScriptHelpers.cpp
 * @brief free functions of the script code (namespace game::script)
 * @details
 *   RegisterCFunction (0x47F3C0: lua_pushcclosure and lua_setglobal), LuaEqualValues (0x47F800), LuaCheckArg (0x47F840). Thiscall with the holder in ECX; the Lua API they call (0x5A3470, 0x5A3CD0, 0x5A4190, 0x5A4210, 0x5A7640 ...) stays original and is not named. Checked: Dark Mission 1 starts with the new DLL (707 hooks); the registration of reg_func is not logged.
 *
 *   `RegisterFunctionTable` (0x47F460, game::script::S4R_RegisterFunctionTable)
 *   registers every {name, function} entry of a table until a null function (through RegisterCFunction, rebuilt). Dead code of the original: the executable has no references to 0x47F460, so the hook is never reached; the rewrite is checked only by the build and checkrets.
 */

/*
 * ScriptHelpers.cpp - the small script functions of the game (RegisterCFunction, LuaEqualValues, LuaCheckArg)
 */
#include "s4.h"
#include "game/script/ScriptHelpers.hpp"

#include "game/script/CGameScriptManager.hpp"
#include "game/script/SLuaHolder.hpp"
#include "game/script/SScriptRegEntry.hpp"

#define g_luaState          GAME_VAR(void *, 0x00A340E4)                                      /* the current Lua state */
#define lua_pushcclosure    ((void (CC_CDECL *)(void *, int))0x005A3CD0)                    /* (function, upvalues) */
#define lua_setglobal       ((void (CC_CDECL *)(const char *))0x005A38B0)
#define lua_toobject        ((int (CC_CDECL *)(int))0x005A3470)                             /* stack value to TObject */
#define lua_equalobjects    ((int (CC_CDECL *)(int, int))0x005A7640)
#define lua_getparam        ((int (CC_CDECL *)(int))0x005A35A0)
#define lua_argcheckvalue   ((int (CC_CDECL *)(int, int))0x005A4190)                       /* (1, index) */
#define lua_argcheckresult  ((void (CC_CDECL *)(int, int, int))0x005A4210)                /* (result, 1, index) */

namespace game::script {

/* 0x47f3c0: the function fn becomes the global name (C function with no upvalues) */
void CC_THISCALL S4R_RegisterCFunction(SLuaHolder *holder, void *fn, const char *name)
{
    g_luaState = holder->L;
    lua_pushcclosure(fn, 0);
    lua_setglobal(name);
}

/* 0x47f800: both values are converted to TObjects first (a, then b), then compared by the Lua core */
bool CC_THISCALL S4R_LuaEqualValues(SLuaHolder *holder, int a, int b)
{
    g_luaState = holder->L;
    int ta = lua_toobject(a);
    int tb = lua_toobject(b);
    return lua_equalobjects(tb, ta) != 0;
}

/* 0x47f840: the argument is fetched, then checked against the expected type of the function (1) */
void CC_THISCALL S4R_LuaCheckArg(SLuaHolder *holder, int index)
{
    g_luaState = holder->L;
    lua_getparam(index);
    int result = lua_argcheckvalue(1, index);
    lua_argcheckresult(result, 1, index);
}

}

namespace game::script {

/* 0x47f460 */
void CC_THISCALL S4R_RegisterFunctionTable(SLuaHolder *holder, const SScriptRegEntry *table)
{
    for (const SScriptRegEntry *e = table; e->fn && e->name; e++)
        S4R_RegisterCFunction(holder, e->fn, e->name);
}

}