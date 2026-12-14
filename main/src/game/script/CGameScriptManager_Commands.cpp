/**
 * @file CGameScriptManager_Commands.cpp
 * @brief CGameScriptManager (static members, 0x47E2C0-0x47E4A0)
 * @details
 *   the commands the scripts call: request_event, request_events, unrequest_event, unrequest_events (argument 1 is the script function, found with CScriptManager::FindRef; argument 2 on is the event, its number truncated; events 1..0x16). The handler lists are `SScriptHandlers::Add` / `Remove` (0x47D620 / 0x47D690, rebuilt in `CGameScriptManager.cpp` with `Find` 0x47D5E0). Checked: Dark 1 calls Add once, traces identical with the three hooks left out; Remove and Find are not reached by Dark 1 or Romans 1 (no `unrequest_event` call in them). _ERRORMESSAGE (0x47E560) is not rebuilt yet (its tail uses the Lua table and string API). Checked: Dark Mission 1 starts with the rebuilt commands (711 hooks); the events themselves are not verified.
 *
 *   `_ERRORMESSAGE` (0x47E560, CGameScriptManager::ErrorMessage)
 *   the game's error hook of the Lua core. Bug of the original kept (no visible effect): it builds a traceback of the Lua stack (0x5A4190, 0x5A4210, 0x5A4350, 0x5A43D0 are the Lua debug helpers, not rebuilt) and frees it without showing it; the rebuild keeps the argument check (a Lua error for a missing message) and the read of the message, and does not build the traceback. Checked: the build, checkrets, and a normal start.
 */

/*
 * CGameScriptManager_Commands.cpp - the commands the game's Lua scripts call: request_event(s) and
 * unrequest_event(s) (the members of CGameScriptManager that register the script functions to the event handlers)
 */
#include "s4.h"
#include "game/script/CGameScriptManager.hpp"
#include "game/script/CScriptManager.hpp"
#include "game/script/ScriptHelpers.hpp"
#include "game/script/SLuaHolder.hpp"

using game::script::CGameScriptManager;

#define g_luaState          GAME_VAR(void *, 0x00A340E4)                             /* the current Lua state */
#define lua_getparam        ((int (CC_CDECL *)(int))0x005A35A0)
#define lua_tonumber        ((double (CC_CDECL *)(int))0x005A3A50)
#define lua_tostring        ((const char *(CC_CDECL *)(int))0x005A3AA0)
namespace game::script {

/* events 1..0x16 have handlers; 0 and above 0x16 are refused (no list is touched) */
void CGameScriptManager::ChangeEvent(CGameScriptManager *m, int ev, int fnIndex, bool add)
{
    if (ev <= 0 || ev >= 0x17)
        return;
    if (add)
        m->handlers[ev].Add(fnIndex);
    else
        m->handlers[ev].Remove(fnIndex);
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
    CGameScriptManager *m = CGameScriptManager::Current();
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
    CGameScriptManager *m = CGameScriptManager::Current();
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
    CGameScriptManager *m = CGameScriptManager::Current();
    SLuaHolder *holder = m->lua;
    S4R_LuaCheckArg(holder, 1);
    g_luaState = holder->L;
    (void)lua_tostring(lua_getparam(1));
}