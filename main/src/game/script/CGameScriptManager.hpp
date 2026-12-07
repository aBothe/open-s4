/* game/CGameScriptManager.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CGAMESCRIPTMANAGER_HPP
#define S4R_CGAMESCRIPTMANAGER_HPP

#include "msvc6.h"

/* CGameScriptManager.cpp */

/* the Lua state the script manager works with (a pointer to a holder of the lua_State, as the original keeps it) */
namespace game::script {
struct SLuaHolder {
    void *L;
};
}

/* the references of the script's functions in the Lua registry (this + 0x10): the state and one reference per
   function the game's scripts defined */
namespace game::script {
struct SScriptRefs {
    int         pad0;
    SLuaHolder *state; /* +0x04 */
    int         pad8;
    int         ref[256]; /* +0x0C: Lua references of the script functions, by id */
};
}

/* the functions of the script that handle one game event: up to 0x40 function ids (0xFF: unused) */
namespace game::script {
struct SScriptHandlers {
    int     count;
    uint8_t ids[0x40];
};
}

/* CGameScriptManager (RTTI, vtable 0x5CC810; the object at *0x7792A0): the game's scripts run on a statically
   linked Lua (the functions at 0x5A3xxx-0x5A4xxx stay original). The game calls the scripts' event handlers
   through it. Handler lists by event: 1 start, 2 start (after the first tick), 3 every 8th tick after tick
   0x8C, 4 every tick, 5 every 5th tick. */
namespace game::script {
class CGameScriptManager {
public:
    void FireEvent(int ev);                                  /* 0x47ddf0 (ret 4): call every handler of the event */
    void FireEvent(int ev, int a);                           /* 0x47de90 (ret 8) */
    void FireEvent(int ev, int a, int b);                    /* 0x47df60 (ret 0xC) */
    void FireEvent(int ev, int a, int b, int c);             /* 0x47e050 (ret 0x10) */
    void FireEvent(int ev, int a, int b, int c, int d);      /* 0x47e160 (ret 0x14) */
    void SetGlobalNumber(const char *name, int value);       /* 0x47dcd0 (ret 8): set a script global to a number */
    /* the commands the scripts call (Lua C functions, registered by the constructor; cdecl, they read the Lua stack
       and the manager is the object at 0x7792A4). request_event(f, e) / request_events(f, e1, ...) add the script
       function f to the handlers of the events, unrequest_event(s) remove it again. */
    static void CC_CDECL RequestEvent();              /* 0x47e2c0 */
    static void CC_CDECL RequestEvents();             /* 0x47e350 */
    static void CC_CDECL UnrequestEvent();            /* 0x47e410 */
    static void CC_CDECL UnrequestEvents();           /* 0x47e4a0 */
    static void CC_CDECL ErrorMessage();              /* 0x47e560: _ERRORMESSAGE(msg), see the .cpp */
    void Update(unsigned tick);                              /* 0x47dd10 (ret 4): the script part of a game tick */
private:
    static void ChangeEvent(CGameScriptManager *m, int ev, int fnIndex, bool add);
    static int  ScriptFunctionIndex(CGameScriptManager *m);
    static int  EventArgument(SLuaHolder *holder, int arg);
    static void SingleEvent(bool add);
    static void ManyEvents(bool add);
public:

    const void      *vtable;                                 /* +0x00 */
    int              pad4;
    int              state;                                  /* +0x08: 1 / 2 before the first tick, then 3 */
    SLuaHolder      *lua;                                    /* +0x0C */
    SScriptRefs     *refs;                                   /* +0x10 */
    char             pad14[8];
    SScriptHandlers  handlers[6];                            /* +0x1C: by event (0 unused here), 0x44 bytes each */
    char             pad_[0x638 - (0x1C + 6 * 0x44)];
    void           (*callback)();                            /* +0x638: replaces the 8-tick events when set */
};
}

void CC_THISCALL S4R_CGameScriptManager_FireEvent0(CGameScriptManager *self, int ev);
void CC_THISCALL S4R_CGameScriptManager_FireEvent1(CGameScriptManager *self, int ev, int a);
void CC_THISCALL S4R_CGameScriptManager_FireEvent2(CGameScriptManager *self, int ev, int a, int b);
void CC_THISCALL S4R_CGameScriptManager_FireEvent3(CGameScriptManager *self, int ev, int a, int b, int c);
void CC_THISCALL S4R_CGameScriptManager_FireEvent4(CGameScriptManager *self, int ev, int a, int b, int c, int d);
void CC_THISCALL S4R_CGameScriptManager_SetGlobalNumber(CGameScriptManager *self, const char *name, int value);
void CC_THISCALL S4R_CGameScriptManager_Update(CGameScriptManager *self, unsigned tick);

#endif
