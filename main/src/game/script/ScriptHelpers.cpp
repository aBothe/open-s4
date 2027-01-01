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
#include "msvc6.h"
#include "lua/LuaCore.hpp"
#include "game/script/ScriptHelpers.hpp"

#include "game/script/CGameScriptManager.hpp"
#include "game/script/SLuaHolder.hpp"
#include "game/script/SScriptRegEntry.hpp"

#define lua_pushcclosure    lua::PushCClosure                    /* (function, upvalues) */
#define lua_setglobal       lua::SetGlobal
#define lua_toobject        lua::Address                             /* stack value to TObject */
#define lua_equalobjects    lua::EqualObj
#define lua_getparam        lua::Lua2C

namespace game::script {

/* 0x47f3c0: the function fn becomes the global name (C function with no upvalues) */
void CC_THISCALL S4R_RegisterCFunction(SLuaHolder *holder, void *fn, const char *name)
{
    holder->Select();
    lua_pushcclosure(fn, 0);
    lua_setglobal(name);
}

/* 0x47f800: both values are converted to TObjects first (a, then b), then compared by the Lua core */
bool CC_THISCALL S4R_LuaEqualValues(SLuaHolder *holder, int a, int b)
{
    holder->Select();
    const void *ta = lua_toobject(a);
    const void *tb = lua_toobject(b);
    return lua_equalobjects(tb, ta) != 0;
}

/* 0x47f840: the argument is fetched, then checked against the expected type of the function (1). The original pushes
 * (1, index) to lua_stackedfunction (0x5A4190 takes only the level) and then (result, 1, index) to lua_currentline
 * (0x5A4210 takes only the function): the extra cdecl arguments are ignored by the callees, so they are not pushed. */
void CC_THISCALL S4R_LuaCheckArg(SLuaHolder *holder, int index)
{
    holder->Select();
    lua_getparam(index);
    const lua::Object result = lua::StackedFunction(1);
    (void)lua::CurrentLine(result);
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