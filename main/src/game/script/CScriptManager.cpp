/*
 * CScriptManager.cpp - CScriptManager, registers the functions of the game's Lua scripts (reg_func)
 */
#include "s4.h"
#include "game/script/CScriptManager.hpp"

#define g_luaState          GAME_VAR(void *, 0x00A340E4)      /* the current Lua state (CGameScriptManager.cpp) */
#define g_pScriptManager    GAME_VAR(game::script::CScriptManager *, 0x007792EC)
#define FUN_0047f3c0_RegisterCFunction ((void (CC_THISCALL *)(game::script::SLuaHolder *, void *, const char *))0x0047F3C0)
#define FUN_0047f800_SameValue         ((bool (CC_THISCALL *)(SLuaHolder *, int, int))0x0047F800)
#define FUN_0047f840_CheckArg          ((void (CC_THISCALL *)(SLuaHolder *, int))0x0047F840)
#define lua_getparam                   ((int (CC_CDECL *)(int))0x005A35A0)
#define lua_isfunction                 ((int (CC_CDECL *)(int))0x005A3A30)
#define lua_pushvalue                  ((void (CC_CDECL *)(int))0x005A3E10)
#define lua_ref                        ((int (CC_CDECL *)(int))0x005A4510)
#define lua_getref                     ((int (CC_CDECL *)(int))0x005A4540)
#define g_scriptRegName                ((const char *)0x005D6714) /* "reg_func" */

namespace game::script {

/* 0x487c60: the holder's Lua state gets reg_func; the manager is the current one */
CScriptManager::CScriptManager(SLuaHolder *h)
{
    vtable = (const void *)0x005D6724;
    holder = h;
    count  = 0;
    for (int i = 0; i < 0x40; i++)
        refs[i] = 0;
    g_pScriptManager = this;
    enabled = 0;
    FUN_0047f3c0_RegisterCFunction(holder, (void *)S4R_ScriptRegFunc, g_scriptRegName);
}

/* 0x487cd0: the current manager is forgotten */
CScriptManager::~CScriptManager() { g_pScriptManager = NULL; }

/* 0x487cf0: the index of the registered function that equals value (the Lua values compare as the game does), -1 */
int CScriptManager::FindRef(int value)
{
    for (int i = 0; i < count; i++) {
        g_luaState = holder->L;
        int stored = lua_getref(refs[i]);
        if (FUN_0047f800_SameValue(holder, value, stored))
            return i;
    }
    return -1;
}

/* 0x487d50: the first argument of the script's call is registered, once, while the manager is enabled and the
 * table has room; the argument is checked (an error for a missing argument) before anything else */
void CScriptManager::Register()
{
    g_luaState = holder->L;
    FUN_0047f840_CheckArg(holder, 1);
    int value = lua_getparam(1);
    if (!enabled)
        return;
    g_luaState = holder->L;
    if (!lua_isfunction(value))
        return;
    if (FindRef(value) != -1)
        return;
    if (count >= 0x40)
        return;
    g_luaState = holder->L;
    lua_pushvalue(value);
    refs[count] = lua_ref(1);
    count++;
}

}

/* 0x487de0: reg_func(f) from a script: the current manager registers f */
void CC_CDECL S4R_ScriptRegFunc()
{
    if (g_pScriptManager)
        g_pScriptManager->Register();
}

/* hook entry points: qualified calls with `this` in ECX */
game::script::CScriptManager *CC_THISCALL S4R_CScriptManager_ctor(game::script::CScriptManager *self, game::script::SLuaHolder *holder)
{
    return new (self) game::script::CScriptManager(holder);
}
void CC_THISCALL S4R_CScriptManager_dtor(game::script::CScriptManager *self) { self->game::script::CScriptManager::~CScriptManager(); }
game::script::CScriptManager *CC_THISCALL S4R_CScriptManager_DeletingDtor(game::script::CScriptManager *self, int flags)
{
    self->game::script::CScriptManager::~CScriptManager();
    if (flags & 1)
        operator delete(self);
    return self;
}
int CC_THISCALL S4R_CScriptManager_FindRef(game::script::CScriptManager *self, int value) { return self->game::script::CScriptManager::FindRef(value); }
void CC_THISCALL S4R_CScriptManager_Register(game::script::CScriptManager *self) { self->game::script::CScriptManager::Register(); }