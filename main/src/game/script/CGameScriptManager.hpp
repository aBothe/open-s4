/* game/CGameScriptManager.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CGAMESCRIPTMANAGER_HPP
#define S4R_CGAMESCRIPTMANAGER_HPP

#include "msvc6.h"
#include "game/StartResourceLevel.hpp"
#include "game/script/SLuaHolder.hpp"
#include "game/script/SScriptRefs.hpp"
#include "game/script/SScriptHandlers.hpp"

/* CGameScriptManager.cpp */

/* CGameScriptManager (RTTI, vtable 0x5CC810; the object at *0x7792A0): the game's scripts run on a statically
   linked Lua (the functions at 0x5A3xxx-0x5A4xxx stay original). The game calls the scripts' event handlers
   through it. Handler lists by event: 1 start, 2 start (after the first tick), 3 every 8th tick after tick
   0x8C, 4 every tick, 5 every 5th tick. */
namespace game::script {
class CGameScriptManager final {
public:
    /* vtable slots 0 to 2, in the original's order: the savegame chunk is read (0x47EB70) and written (0x47EBE0), both
       stdcall with the object as the first argument and ret 8; the deleting destructor is slot 2 (0x47D7B0). */
    virtual void CC_STDCALL LoadChunk(void *s);
    virtual void CC_STDCALL SaveChunk(void *s);
    virtual ~CGameScriptManager() noexcept(false);
    /* the current object (0x7792A4), set by the constructor and read by the script commands: a pointer, not the object */
    static CGameScriptManager *&Current() { static CGameScriptManager * value{}; return value; }
    /* the script manager of the game run (0x7792A0), written by 0x4E481C and cleared by 0x4E52E5: a pointer. It is what
       the game itself calls; Current() (0x7792A4) is what the script commands read. */
    static CGameScriptManager *&OfGameRun() { static CGameScriptManager * value{}; return value; }
    CGameScriptManager();                                    /* 0x47d740 (ret 0): empty handler lists, the object is the
                                                                current one (0x7792A4), then Init */
    /* 0x47ef90 (cdecl, one argument; ret 0): the file name after the last path separator, see the loader .cpp */
    static const char *ScriptBaseName(const char *path);
    void Load(const void *data, unsigned size);              /* 0x47db10 (ret 8): the script text is kept, the handlers are cleared */
    void Start();                                            /* 0x47db40 (ret 0): runs the text, register_functions, new_game */
    void LoadScript(const char *text, unsigned len, const char *file, bool flag); /* 0x47ec40 (ret 0x10): see CGameScriptManager_Loader.cpp */
    void StartResources(::game::StartResourceLevel level, int a, int b, int c, int d); /* 0x47db80 (ret 0x14): see CGameScriptManager_Resources.cpp */
    void FireEvent(int ev);                               /* 0x47ddf0 (ret 4): call every handler of the event */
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
    static void CC_CDECL ScriptIdle();                /* 0x485460 (cdecl, no arguments; ret 0): the idle step, see the .cpp */
    static void CC_CDECL SendPlayerStateEvents();     /* 0x4850B0 (cdecl, no arguments; ret 0): the player state events, see the .cpp */
    static bool CC_CDECL CheckVictory(const char *a, const char *b); /* 0x485230 (cdecl, two arguments; ret 0; the result is al), see the .cpp */
    /* 0x485480 (cdecl, no arguments; ret 0; void): the callback at +0x638, set for game type mode 3 (CStateGame_InitGameRun.cpp).
       It runs the player state events and the victory check, then, from 60 minutes of game time on, sends the victory event 0x37
       with the winner by the kind counts (the name is a guess from that). */
    static void CC_CDECL TimeLimitVictory();
    /* 0x485090 (cdecl, one argument (the player); ret 0; the result is 0 or 1 in eax): true when CBuildingLists::ReachedFlaggedCount
       (player, 1) answers false, i.e. the player has no flagged object of the five kinds. The name is a guess from the use. */
    static bool CC_CDECL PlayerHasNoListedBuilding(int player);
    /* 0x484B90 (cdecl, one argument (the name); ret 0): the value of the name table entry (table at 0x5CC9D8, 0xEFC entries of
       {value, name}) whose name equals the argument; 0xEFC when none does, or when the argument is null or empty. */
    static int CC_CDECL LookupNameValue(const char *name);
    /* the value of name table entry id (the dword at 0x5CC9D8 + 8 * id in the exe); id is below 0xEFC */
    static uint32_t NameTableValue(unsigned id);
    void Update(unsigned tick);                              /* 0x47dd10 (ret 4): the script part of a game tick */
private:
    static void ChangeEvent(CGameScriptManager *m, int ev, int fnIndex, bool add);
    static int  ScriptFunctionIndex(CGameScriptManager *m);
    static int  EventArgument(SLuaHolder *holder, int arg);
    static void SingleEvent(bool add);
    static void ManyEvents(bool add);
public:
    void Init();                                             /* 0x47d7f0 (ret 0): the Lua state, the CScriptManager, the
                                                                command functions, the table Vars and the library tables (public for the hook thunk) */
    void Release();                                          /* 0x47d940: the registry, the Lua state and the text are freed */
public:
    bool SetBuffer(const void *data, unsigned size);         /* 0x47d9a0 (ret 8): copies the text and runs it (public for the hook thunk) */
    void ClearHandlers();                                    /* 0x47d910: every handler list empty (public for the hook thunk) */
    void RunBuffer();                                        /* 0x47da20: runs the text again, when there is one (public for the hook thunk) */
    void RegisterFunctions();                                /* 0x47da40: the global register_functions, while the registry is enabled (public for the hook thunk) */
    void CallNewGame();                                      /* 0x47dab0: the global new_game (public for the hook thunk) */
    void LoadBody(void *s);                                  /* 0x47ea20 (ret 4): the state, read (see CGameScriptManager_SaveLoad.cpp) */
    void SaveBody(void *s);                                  /* 0x47eaf0 (ret 4): the state, written */
    void GetVars(double *out, int n);                        /* 0x47e8f0 (ret 8): Vars.Save1 .. Save<n> as numbers */
    void SetVars(const double *in, int n);                   /* 0x47e980 (ret 8): the same keys set to numbers */
public:
    /* +0x00 is the vptr of the class (virtual slots above) */
    int              loadState;                              /* +0x04: 1 after Load (the script text is there), 3 after Start */
    int              state;                                  /* +0x08: 1 / 2 before the first tick, then 3 */
    SLuaHolder      *lua;                                    /* +0x0C */
    SScriptRefs     *refs;                                   /* +0x10 */
    void            *buffer;                                 /* +0x14: the script text (a copy), 0 when none */
    unsigned         bufferSize;                             /* +0x18 */
    SScriptHandlers  handlers[0x17];                         /* +0x1C: by event (0 unused), 0x44 bytes each, 23 events */
    char             pad_[0x638 - (0x1C + 0x17 * 0x44)];
    void           (*callback)();                            /* +0x638: replaces the 8-tick events when set */
};

static_assert(offsetof(CGameScriptManager, loadState) == 0x4, "CGameScriptManager::loadState");
static_assert(offsetof(CGameScriptManager, handlers) == 0x1C, "CGameScriptManager::handlers");
static_assert(offsetof(CGameScriptManager, callback) == 0x638, "CGameScriptManager::callback");
}

void CC_THISCALL S4R_CGameScriptManager_FireEvent0(game::script::CGameScriptManager *self, int ev);
void CC_THISCALL S4R_CGameScriptManager_FireEvent1(game::script::CGameScriptManager *self, int ev, int a);
void CC_THISCALL S4R_CGameScriptManager_FireEvent2(game::script::CGameScriptManager *self, int ev, int a, int b);
void CC_THISCALL S4R_CGameScriptManager_FireEvent3(game::script::CGameScriptManager *self, int ev, int a, int b, int c);
void CC_THISCALL S4R_CGameScriptManager_FireEvent4(game::script::CGameScriptManager *self, int ev, int a, int b, int c, int d);
void CC_THISCALL S4R_CGameScriptManager_SetGlobalNumber(game::script::CGameScriptManager *self, const char *name, int value);
void CC_THISCALL S4R_CGameScriptManager_Update(game::script::CGameScriptManager *self, unsigned tick);
game::script::CGameScriptManager *CC_THISCALL S4R_CGameScriptManager_ctor(game::script::CGameScriptManager *self);
void CC_THISCALL S4R_CGameScriptManager_Start(game::script::CGameScriptManager *self);
void CC_THISCALL S4R_CGameScriptManager_Load(game::script::CGameScriptManager *self, const void *data, unsigned size);
void CC_THISCALL S4R_CGameScriptManager_LoadScript(game::script::CGameScriptManager *self, const char *text, unsigned len, const char *file, int flag);
void CC_STDCALL S4R_CGameScriptManager_LoadChunk(game::script::CGameScriptManager *self, void *s);
void CC_STDCALL S4R_CGameScriptManager_SaveChunk(game::script::CGameScriptManager *self, void *s);
void CC_THISCALL S4R_CGameScriptManager_Release(game::script::CGameScriptManager *self); /* 0x47D940 */
void CC_THISCALL S4R_CGameScriptManager_GetVars(game::script::CGameScriptManager *self, double *out, int n); /* 0x47E8F0 */
void CC_THISCALL S4R_CGameScriptManager_SetVars(game::script::CGameScriptManager *self, const double *in, int n); /* 0x47E980 */
void CC_THISCALL S4R_CGameScriptManager_ClearHandlers(game::script::CGameScriptManager *self); /* 0x47D910 */
void CC_THISCALL S4R_CGameScriptManager_RunBuffer(game::script::CGameScriptManager *self);     /* 0x47DA20 */
void CC_THISCALL S4R_CGameScriptManager_RegisterFunctions(game::script::CGameScriptManager *self); /* 0x47DA40 */
void CC_THISCALL S4R_CGameScriptManager_CallNewGame(game::script::CGameScriptManager *self);      /* 0x47DAB0 */
void CC_THISCALL S4R_CGameScriptManager_StartResources(game::script::CGameScriptManager *self, ::game::StartResourceLevel level, int a, int b, int c, int d);
void CC_THISCALL S4R_CGameScriptManager_DeletingDtor(game::script::CGameScriptManager *self, int flags);
void CC_THISCALL S4R_CGameScriptManager_Dtor(game::script::CGameScriptManager *self);                 /* 0x47D7D0 */
int CC_THISCALL S4R_CGameScriptManager_SetBuffer(game::script::CGameScriptManager *self, const void *data, unsigned size); /* 0x47D9A0 */
void CC_THISCALL S4R_CGameScriptManager_LoadBody(game::script::CGameScriptManager *self, void *s);    /* 0x47EA20 */
void CC_THISCALL S4R_CGameScriptManager_SaveBody(game::script::CGameScriptManager *self, void *s);    /* 0x47EAF0 */
const char *CC_CDECL S4R_CGameScriptManager_ScriptBaseName(const char *path);                        /* 0x47EF90 */
void CC_CDECL S4R_CGameScriptManager_SendPlayerStateEvents(); /* 0x4850B0 */
bool CC_CDECL S4R_CGameScriptManager_CheckVictory(const char *a, const char *b); /* 0x485230 */
void CC_CDECL S4R_CGameScriptManager_TimeLimitVictory(); /* 0x485480 */
int CC_CDECL S4R_CGameScriptManager_PlayerHasNoListedBuilding(int player); /* 0x485090 */
int CC_CDECL S4R_CGameScriptManager_LookupNameValue(const char *name); /* 0x484B90 */
void CC_THISCALL S4R_CGameScriptManager_Init(game::script::CGameScriptManager *self); /* 0x47D7F0 */

#endif
