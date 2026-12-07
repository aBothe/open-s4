/*
 * CGameScriptManager_Commands.cpp - the commands the game's Lua scripts call: request_event(s) and
 * unrequest_event(s) (the members of CGameScriptManager that register the script functions to the event handlers)
 */
#include "s4.h"
#include "game/script/CGameScriptManager.hpp"
#include "game/script/CScriptManager.hpp"
#include "game/script/ScriptHelpers.hpp"

#define g_scriptObject      GAME_VAR(game::script::CGameScriptManager *, 0x007792A4) /* the object of CGameScriptManager */
#define g_luaState          GAME_VAR(void *, 0x00A340E4)                             /* the current Lua state */
#define lua_getparam        ((int (CC_CDECL *)(int))0x005A35A0)
#define lua_tonumber        ((double (CC_CDECL *)(int))0x005A3A50)
#define lua_tostring        ((const char *(CC_CDECL *)(int))0x005A3AA0)
/* the handler list of an event (SScriptHandlers, thiscall with the function's index): the game's own functions */
#define FUN_0047d620_AddHandler    ((void (CC_THISCALL *)(void *, int))0x0047D620)
#define FUN_0047d690_RemoveHandler ((void (CC_THISCALL *)(void *, int))0x0047D690)

namespace game::script {

/* the handler list of event ev: the handlers of CGameScriptManager start at +0x1C, 0x44 bytes per event (only
 * events 1..0x16 are used; the header's array of 6 covers the first events only) */
static void *HandlerList(CGameScriptManager *m, int ev) { return (char *)m + 0x1C + ev * 0x44; }

/* events 1..0x16 have handlers; 0 and above 0x16 are refused (no list is touched) */
void CGameScriptManager::ChangeEvent(CGameScriptManager *m, int ev, int fnIndex, bool add)
{
    if (ev <= 0 || ev >= 0x17)
        return;
    if (add)
        FUN_0047d620_AddHandler(HandlerList(m, ev), fnIndex);
    else
        FUN_0047d690_RemoveHandler(HandlerList(m, ev), fnIndex);
}

/* the function (argument 1) must be known to the script manager: its index is the handler id */
int CGameScriptManager::ScriptFunctionIndex(CGameScriptManager *m)
{
    SLuaHolder *holder = m->lua;
    S4R_LuaCheckArg(holder, 1);
    int fn = lua_getparam(1);
    return ((CScriptManager *)m->refs)->FindRef(fn);
}

/* the Lua argument `arg` as an event number (the number is truncated, as the game's _ftol does) */
int CGameScriptManager::EventArgument(SLuaHolder *holder, int arg)
{
    g_luaState = holder->L;
    return (int)lua_tonumber(lua_getparam(arg));
}

/* request_event(f, e) / unrequest_event(f, e): one event, given as argument 2 */
void CGameScriptManager::SingleEvent(bool add)
{
    CGameScriptManager *m = g_scriptObject;
    int index = ScriptFunctionIndex(m);
    if (index == -1)
        return;
    S4R_LuaCheckArg(m->lua, 2);
    ChangeEvent(m, EventArgument(m->lua, 2), index, add);
}

/* request_events(f, e1, e2, ...) / unrequest_events(f, ...): every argument from 2 on is an event; the list ends
 * with the first missing argument */
void CGameScriptManager::ManyEvents(bool add)
{
    CGameScriptManager *m = g_scriptObject;
    SLuaHolder *holder = m->lua;
    int index = ScriptFunctionIndex(m);
    if (index == -1)
        return;
    g_luaState = holder->L;
    if (!lua_getparam(2))
        return;
    for (int arg = 2;;) {
        S4R_LuaCheckArg(holder, arg);
        ChangeEvent(m, EventArgument(holder, arg), index, add);
        arg++;
        g_luaState = holder->L;
        if (!lua_getparam(arg))
            break;
    }
}

/* 0x47e2c0 */
void CC_CDECL CGameScriptManager::RequestEvent() { SingleEvent(true); }
/* 0x47e350 */
void CC_CDECL CGameScriptManager::RequestEvents() { ManyEvents(true); }
/* 0x47e410 */
void CC_CDECL CGameScriptManager::UnrequestEvent() { SingleEvent(false); }
/* 0x47e4a0 */
void CC_CDECL CGameScriptManager::UnrequestEvents() { ManyEvents(false); }

}

/* 0x47e560: _ERRORMESSAGE(msg): the game's error hook of the Lua core. The argument must be a string (CheckArg
 * raises the Lua error for a missing one, as the original does).
 * bug of the original kept: the original then builds a traceback (the function and line of every level of the Lua
 * stack, read through 0x5A4190 / 0x5A4210 / 0x5A4350 / 0x5A43D0) into a std::string, and frees it without showing
 * it anywhere. The rebuild does not build that text: the traceback has no visible effect and only reads the stack. */
void CC_CDECL CGameScriptManager::ErrorMessage()
{
    CGameScriptManager *m = g_scriptObject;
    SLuaHolder *holder = m->lua;
    S4R_LuaCheckArg(holder, 1);
    g_luaState = holder->L;
    (void)lua_tostring(lua_getparam(1));
}