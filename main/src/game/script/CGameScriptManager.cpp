/*
 * CGameScriptManager.cpp - CGameScriptManager (0x7792A0): the event handlers of the game's Lua scripts
 *
 * The scripts run on a Lua that is linked into S4_Main.exe (functions 0x5A3xxx-0x5A4xxx, stay original). Its API
 * is the old one that works on a global current state (0xA340E4): every call is preceded by setting it. The
 * loading of the scripts, the registration of the script functions and the commands the scripts call are original.
 */
#include "s4.h"

#define g_luaState        GAME_VAR(void *, 0x00A340E4) /* the current Lua state */
#define lua_beginblock    ((void (CC_CDECL *)(void))0x005A4460)
#define lua_endblock      ((void (CC_CDECL *)(void))0x005A44C0)
#define lua_getref        ((int (CC_CDECL *)(int))0x005A4540)
#define lua_callfunction  ((int (CC_CDECL *)(int))0x005A35C0)
#define lua_pushnumber    ((void (CC_CDECL *)(double))0x005A3C00)
#define lua_setglobal     ((void (CC_CDECL *)(const char *))0x005A38B0)
#define FUN_00485460_Script_Idle ((void (CC_CDECL *)(void))0x00485460)
#define g_pGameType       GAME_VAR(char *, 0x00A326C0)

static_assert(offsetof(CGameScriptManager, state) == 0x08, "CGameScriptManager layout");
static_assert(offsetof(CGameScriptManager, handlers) == 0x1C, "CGameScriptManager layout");
static_assert(offsetof(CGameScriptManager, callback) == 0x638, "CGameScriptManager layout");
static_assert(offsetof(SScriptRefs, ref) == 0x0C, "SScriptRefs layout");
static_assert(sizeof(SScriptHandlers) == 0x44, "SScriptHandlers layout");

#define SELECT_STATE(holder) (g_luaState = (holder)->L)

/* the handlers of an event: each one's function reference is pushed with the arguments and called */
static void CallHandlers(CGameScriptManager *m, int ev, const int *args, int argc)
{
    SELECT_STATE(m->lua);
    lua_beginblock();
    SScriptHandlers &h = m->handlers[ev];
    for (int i = 0; i < h.count; i++) {
        uint8_t id = h.ids[i];
        if (id == 0xFF)
            continue;
        SScriptRefs *refs = m->refs;
        for (int k = 0; k < argc; k++) {
            SELECT_STATE(refs->state);
            lua_pushnumber((double)args[k]);
        }
        SELECT_STATE(refs->state);
        int fn = lua_getref(refs->ref[id]);
        SELECT_STATE(refs->state);
        lua_callfunction(fn);
    }
    SELECT_STATE(m->lua);
    lua_endblock();
}

/* 0x47DDF0 .. 0x47E160 */
void CGameScriptManager::FireEvent(int ev) { CallHandlers(this, ev, NULL, 0); }
void CGameScriptManager::FireEvent(int ev, int a)
{
    int args[1] = {a};
    CallHandlers(this, ev, args, 1);
}
void CGameScriptManager::FireEvent(int ev, int a, int b)
{
    int args[2] = {a, b};
    CallHandlers(this, ev, args, 2);
}
void CGameScriptManager::FireEvent(int ev, int a, int b, int c)
{
    int args[3] = {a, b, c};
    CallHandlers(this, ev, args, 3);
}
void CGameScriptManager::FireEvent(int ev, int a, int b, int c, int d)
{
    int args[4] = {a, b, c, d};
    CallHandlers(this, ev, args, 4);
}

/* 0x47DCD0 */
void CGameScriptManager::SetGlobalNumber(const char *name, int value)
{
    SLuaHolder *holder = lua;
    SELECT_STATE(holder);
    lua_pushnumber((double)value);
    SELECT_STATE(holder);
    lua_setglobal(name);
}

/* 0x47DD10: the start events in the first ticks, the every-tick events, every 5th tick, and every 8th tick after
   tick 0x8C (unless the game type's +0x34 is set) either a callback, or the idle step when no handler is set for
   event 3, else event 3 */
void CGameScriptManager::Update(unsigned tick)
{
    if (state == 1) {
        if (handlers[1].count > 0)
            FireEvent(1);
        if (handlers[2].count > 0)
            FireEvent(2);
        state = 3;
    } else if (state == 2) {
        if (handlers[2].count > 0)
            FireEvent(2);
        state = 3;
    }
    if (handlers[4].count > 0)
        FireEvent(4);
    if (tick % 5 == 0 && handlers[5].count > 0)
        FireEvent(5);
    if ((tick & 7) == 0 && 0x8C < tick && !g_pGameType[0x34]) {
        if (callback) {
            callback();
            return;
        }
        if (handlers[3].count == 0) {
            FUN_00485460_Script_Idle();
            return;
        }
        if (handlers[3].count > 0)
            FireEvent(3);
    }
}

void CC_THISCALL S4R_CGameScriptManager_FireEvent0(CGameScriptManager *self, int ev) { self->FireEvent(ev); }
void CC_THISCALL S4R_CGameScriptManager_FireEvent1(CGameScriptManager *self, int ev, int a) { self->FireEvent(ev, a); }
void CC_THISCALL S4R_CGameScriptManager_FireEvent2(CGameScriptManager *self, int ev, int a, int b) { self->FireEvent(ev, a, b); }
void CC_THISCALL S4R_CGameScriptManager_FireEvent3(CGameScriptManager *self, int ev, int a, int b, int c) { self->FireEvent(ev, a, b, c); }
void CC_THISCALL S4R_CGameScriptManager_FireEvent4(CGameScriptManager *self, int ev, int a, int b, int c, int d)
{
    self->FireEvent(ev, a, b, c, d);
}
void CC_THISCALL S4R_CGameScriptManager_SetGlobalNumber(CGameScriptManager *self, const char *name, int value)
{
    self->SetGlobalNumber(name, value);
}
void CC_THISCALL S4R_CGameScriptManager_Update(CGameScriptManager *self, unsigned tick) { self->Update(tick); }
