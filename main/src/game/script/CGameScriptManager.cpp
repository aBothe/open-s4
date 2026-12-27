/**
 * @file CGameScriptManager.cpp
 * @brief CGameScriptManager
 * @details
 *   CGameScriptManager, the event handlers of the game's Lua scripts
 *
 *
 *   `Script_Idle` (0x485460) and its helpers 0x4850B0, 0x485230, 0x485090 (original, boundary): CGameScriptManager (the team state at 0x7D1BF4, the team list at 0x8077B0, the team count at 0x8076D0).
 */

/*
 * CGameScriptManager.cpp - CGameScriptManager (0x7792A0): the event handlers of the game's Lua scripts
 *
 * The scripts run on a Lua that is linked into S4_Main.exe (functions 0x5A3xxx-0x5A4xxx, stay original). Its API
 * is the old one that works on a global current state (0xA340E4): every call is preceded by setting it. The
 * loading of the scripts, the registration of the script functions and the commands the scripts call are original.
 */
#include "s4.h"
#include "lua/LuaCore.hpp"
#include "game/PlayerTeams.hpp"
#include "game/script/CGameScriptManager.hpp"
#include "game/script/CScriptManager.hpp"
#include "game/script/ScriptHelpers.hpp"
#include "game/script/ScriptLoader.hpp"
#include "game/script/SLuaHolder.hpp"
#include "game/script/SScriptRefs.hpp"
#include "game/script/SScriptHandlers.hpp"
#include "game/CGameType.hpp"
#include "game/CPlayerManager.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "game/ai/CAIMain.hpp"
#include "engine/IEventEngine.hpp"
#include "UnwindGuard.hpp"

using game::script::CGameScriptManager;
using game::script::SScriptHandlers;
using game::script::SScriptRefs;

#define lua_newtable      lua::CreateTable   /* an empty table on the stack, its index (inferred from its callees) */
#define lua_pushvalue     lua::PushObject
#define LUA_SCRIPT_VARS   "Vars"                                 /* the global table the library fills (the data cell 0x62CB38 points to it) */
#define lua_getglobal     lua::GetGlobal /* the value of a global, as a stack object */
#define lua_isnil         lua::IsNil          /* 1 for nil */
#define lua_isfunction    lua::IsFunction
#define lua_doBuffer      lua::DoBuffer /* runs a text, 0 when it ran */
#define lua_beginblock    lua::BeginBlock
#define lua_endblock      lua::EndBlock
#define lua_getref        lua::GetRef
#define lua_callfunction  lua::CallFunction
#define lua_pushnumber    lua::PushNumber
#define lua_setglobal     lua::SetGlobal

static_assert(offsetof(CGameScriptManager, state) == 0x08, "CGameScriptManager layout");
static_assert(offsetof(CGameScriptManager, handlers) == 0x1C, "CGameScriptManager layout");
static_assert(offsetof(CGameScriptManager, callback) == 0x638, "CGameScriptManager layout");
static_assert(offsetof(SScriptRefs, ref) == 0x0C, "SScriptRefs layout");
static_assert(sizeof(SScriptHandlers) == 0x44, "SScriptHandlers layout");

namespace game::script {

/* 0x47d5e0: the first index whose id equals fn, -1 when none */
int SScriptHandlers::Find(int fn)
{
    for (int i = 0; i < count; i++) {
        if ((int)ids[i] == fn)
            return i;
    }
    return -1;
}

/* 0x47d620: fn is added unless it is there already. It goes into the first free slot (0xFF), else to the end of the
   list; the list has no maximum (bug of the original kept: 0x40 ids per event are not checked, so a 65th handler
   writes past the array into the next event's list). */
void SScriptHandlers::Add(int fn)
{
    int freeSlot = -1;
    for (int i = 0; i < count; i++) {
        if ((int)ids[i] == fn)
            return;
        if (ids[i] == 0xFF && freeSlot < 0)
            freeSlot = i;
    }
    if (freeSlot < 0)
        freeSlot = count++;
    ids[freeSlot] = (uint8_t)fn;
}

/* 0x47d690: fn's slot becomes free; the count is trimmed past the free slots at the end of the list (the last
   slot is kept even when it is free, so a list with only free slots has count 1) */
void SScriptHandlers::Remove(int fn)
{
    int slot = Find(fn);
    if (slot < 0)
        return;
    ids[slot] = 0xFF;
    int n = count - 1;
    while (n > 0 && ids[n] == 0xFF)
        n--;
    count = n + 1;
}

}

/* hook entry points: qualified calls with `this` in ECX */
int CC_THISCALL S4R_SScriptHandlers_Find(game::script::SScriptHandlers *self, int fn) { return self->Find(fn); }
void CC_THISCALL S4R_SScriptHandlers_Add(game::script::SScriptHandlers *self, int fn) { self->Add(fn); }
void CC_THISCALL S4R_SScriptHandlers_Remove(game::script::SScriptHandlers *self, int fn) { self->Remove(fn); }

/* the handlers of an event: each one's function reference is pushed with the arguments and called */
static void CallHandlers(CGameScriptManager *m, int ev, const int *args, int argc)
{
    m->lua->Select();
    lua_beginblock();
    SScriptHandlers &h = m->handlers[ev];
    for (int i = 0; i < h.count; i++) {
        uint8_t id = h.ids[i];
        if (id == 0xFF)
            continue;
        SScriptRefs *refs = m->refs;
        for (int k = 0; k < argc; k++) {
            refs->state->Select();
            lua_pushnumber((double)args[k]);
        }
        refs->state->Select();
        int fn = lua_getref(refs->ref[id]);
        refs->state->Select();
        lua_callfunction(fn);
    }
    m->lua->Select();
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

static_assert(sizeof(CGameScriptManager) == 0x63C, "CGameScriptManager size");

/* 0x47d740 (ret 0): the handler lists start empty (every id 0xFF), no Lua state yet; the object becomes the current
   one (0x7792A4) and Init sets up the scripts */
CGameScriptManager::CGameScriptManager()
{
    for (int i = 0; i < 0x17; i++) {
        handlers[i].count = 0;
        for (int k = 0; k < 0x40; k++)
            handlers[i].ids[k] = 0xFF;
    }
    vtable = (const void *)0x005CC810;
    loadState = 0;
    state = 0;
    lua = NULL;
    refs = NULL;
    buffer = NULL;
    bufferSize = 0;
    callback = NULL;
    Current() = this;
    Init();
}

/* 0x47d7f0 (ret 0): the holder of the Lua state (4 bytes, opened by 0x47f060) and the CScriptManager (0x110 bytes)
   that registers the script functions; the five command functions are registered as globals; the global table
   Vars is created; the two command libraries are registered (ScriptLibraries.cpp). */
void CGameScriptManager::Init()
{
    void *holderMem = operator new(sizeof(SLuaHolder));
    /* state 0 of the original's frame: a throw from the holder's constructor frees its block */
    msvc6::UnwindGuard freeHolder([&] { operator delete(holderMem); });
    lua = holderMem ? S4R_LuaHolderCreate((SLuaHolder *)holderMem) : NULL;
    freeHolder.Dismiss();

    void *managerMem = operator new(0x110);
    /* state 1: a throw from the manager's constructor frees its block (the holder stays with the object) */
    msvc6::UnwindGuard freeManager([&] { operator delete(managerMem); });
    refs = managerMem ? (SScriptRefs *)new (managerMem) game::script::CScriptManager(lua) : NULL;
    freeManager.Dismiss();

    S4R_RegisterCFunction(lua, (void *)CGameScriptManager::RequestEvent, "request_event");
    S4R_RegisterCFunction(lua, (void *)CGameScriptManager::RequestEvents, "request_events");
    S4R_RegisterCFunction(lua, (void *)CGameScriptManager::UnrequestEvent, "unrequest_event");
    S4R_RegisterCFunction(lua, (void *)CGameScriptManager::UnrequestEvents, "unrequest_events");
    S4R_RegisterCFunction(lua, (void *)CGameScriptManager::ErrorMessage, "_ERRORMESSAGE");

    lua->Select();
    int table = lua_newtable();
    lua_pushvalue(table);
    lua_setglobal(LUA_SCRIPT_VARS);

    /* the library tables of the commands: the constants and numbers (0x4875f0), then the function tables (0x487750) */
    game::script::S4R_LuaConstantLibraries(lua);
    game::script::S4R_LuaFunctionLibraries(lua);
    char checkFlag[4] = "";
    GetEnvironmentVariableA("S4REBUILD_LUACHECK", checkFlag, sizeof checkFlag);
    S4R_Log("script manager initialised, S4REBUILD_LUACHECK '%s'", checkFlag);
    if (checkFlag[0] == '1')
        game::script::S4R_LuaCheckLibraries(lua);
}

static_assert(offsetof(CGameScriptManager, loadState) == 0x04, "CGameScriptManager layout");
static_assert(offsetof(CGameScriptManager, buffer) == 0x14, "CGameScriptManager layout");
static_assert(offsetof(CGameScriptManager, bufferSize) == 0x18, "CGameScriptManager layout");

/* 0x47d910: every handler list empty (the constructor's loop) */
void CGameScriptManager::ClearHandlers()
{
    for (int i = 0; i < 0x17; i++) {
        handlers[i].count = 0;
        for (int k = 0; k < 0x40; k++)
            handlers[i].ids[k] = 0xFF;
    }
}

/* 0x47d9a0 (ret 8): the text is copied into a new buffer and run once. Without text the buffer is cleared and the
   result is false. The result of the run is not checked (as the original). */
bool CGameScriptManager::SetBuffer(const void *data, unsigned size)
{
    if (data == NULL || size == 0) {
        buffer = NULL;
        bufferSize = 0;
        return false;
    }
    unsigned char *copy = (unsigned char *)operator new(size);
    bufferSize = size;
    buffer = copy;
    const unsigned char *src = (const unsigned char *)data;
    for (unsigned i = 0; i < size; i++)
        copy[i] = src[i];
    lua_doBuffer(buffer, size, NULL);
    return buffer != NULL;
}

/* 0x47da20: the text runs again, when there is one */
void CGameScriptManager::RunBuffer()
{
    if (buffer && bufferSize)
        lua_doBuffer(buffer, bufferSize, NULL);
}

/* 0x47da40: the global register_functions, when it is a value: the registry is enabled while it runs (so the
   functions it registers are kept), then disabled again */
void CGameScriptManager::RegisterFunctions()
{
    lua->Select();
    if (lua_isnil(lua_getglobal("register_functions")))
        return;
    game::script::CScriptManager *registry = (game::script::CScriptManager *)refs;
    registry->enabled = 1;
    lua->Select();
    int fn = lua_getglobal("register_functions");
    if (lua_isfunction(fn))
        lua_callfunction(fn);
    registry->enabled = 0;
}

/* 0x47dab0: the global new_game, when it is a function */
void CGameScriptManager::CallNewGame()
{
    lua->Select();
    if (lua_isnil(lua_getglobal("new_game")))
        return;
    lua->Select();
    int fn = lua_getglobal("new_game");
    if (lua_isfunction(fn))
        lua_callfunction(fn);
}

/* 0x47db10 (ret 8): the text is kept (and run), the handler lists are cleared, the load state is 1 */
void CGameScriptManager::Load(const void *data, unsigned size)
{
    SetBuffer(data, size);
    ClearHandlers();
    loadState = 1;
}

/* 0x47db40 (ret 0): with text, it runs again, register_functions runs and, for the load state 1, new_game. Then the
   start state takes the load state, which becomes 3. */
void CGameScriptManager::Start()
{
    if (buffer) {
        RunBuffer();
        RegisterFunctions();
        if (loadState == 1)
            CallNewGame();
    }
    state = loadState;
    loadState = 3;
}

/* 0x47d940 (ret 0): the registry is deleted through its vtable (flag 1), the Lua state is closed and freed, the text
   is freed; the load state and the callback are cleared (the start state is left as it is, as in the original) */
void CGameScriptManager::Release()
{
    if (refs) {
        ((void (CC_THISCALL *)(void *, int))VFUNC(refs, 0))(refs, 1);
        refs = NULL;
    }
    if (lua) {
        S4R_LuaHolderDestroy(lua);
        operator delete(lua);
        lua = NULL;
    }
    if (buffer) {
        operator delete(buffer);
        buffer = NULL;
    }
    bufferSize = 0;
    loadState = 0;
    callback = NULL;
}

/* 0x47d7d0 (ret 0): the destructor: Release, then the current object (0x7792A4) is cleared */
CGameScriptManager::~CGameScriptManager() noexcept(false)
{
    Release();
    Current() = NULL;
}

/* 0x47DCD0 */
void CGameScriptManager::SetGlobalNumber(const char *name, int value)
{
    SLuaHolder *holder = lua;
    holder->Select();
    lua_pushnumber((double)value);
    holder->Select();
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
    if ((tick & 7) == 0 && 0x8C < tick && !reinterpret_cast<char *>(game::CGameType::Current())[0x34]) {
        if (callback) {
            callback();
            return;
        }
        if (handlers[3].count == 0) {
            ScriptIdle();
            return;
        }
        if (handlers[3].count > 0)
            FireEvent(3);
    }
}

/* 0x47d7f0 (thiscall, ret 0): CGameScriptManager::Init, the hook of the address (the constructor calls the method) */
void CC_THISCALL S4R_CGameScriptManager_Init(CGameScriptManager *self)
{
    self->Init();
    S4R_NO_TAIL_JUMP();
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
game::script::CGameScriptManager *CC_THISCALL S4R_CGameScriptManager_ctor(game::script::CGameScriptManager *self)
{
    return new (self) game::script::CGameScriptManager();
}
void CC_THISCALL S4R_CGameScriptManager_Start(game::script::CGameScriptManager *self) { self->Start(); }
void CC_THISCALL S4R_CGameScriptManager_Load(game::script::CGameScriptManager *self, const void *data, unsigned size) { self->Load(data, size); }

/* hook entry: 0x0047D940 (thiscall; ret 0): the registry, the Lua state, the text and the load state are freed or cleared */
void CC_THISCALL S4R_CGameScriptManager_Release(game::script::CGameScriptManager *self)
{
    self->Release();
    S4R_NO_TAIL_JUMP();
}
void CC_THISCALL S4R_CGameScriptManager_DeletingDtor(game::script::CGameScriptManager *self, int flags)
{
    self->game::script::CGameScriptManager::~CGameScriptManager();
    if (flags & 1)
        operator delete(self);
}

/* 0x47DA20 (thiscall, no arguments; ret 0): the thunk of RunBuffer. The body calls lua_doBuffer directly; the original calls
   its stdcall wrapper 0x47F100, whose status result this caller discards, so the effect is the same. */
/* the player records of the game: 0x90 bytes each, player p at 0x7D1B64 + p * 0x90; the first byte is the state flag
   that the idle step tests (odd or even) */
static uint8_t *PlayerRecord(uint32_t player)
{
    return reinterpret_cast<uint8_t *>(static_cast<uintptr_t>(0x007D1B64u + player * 0x90u));
}

/* the zero-ended list of the players of a team (1-based): 0x20 bytes (eight dwords) at 0x8077B0 + (team - 1) * 0x20 */
static const uint32_t *TeamPlayers(int team)
{
    return reinterpret_cast<const uint32_t *>(static_cast<uintptr_t>(0x008077B0u + static_cast<uint32_t>(team - 1) * 0x20u));
}

/* 0x485090 (cdecl, one argument (the player); ret 0): the building lists (the object at 0x6E4F80) answer ReachedFlaggedCount
   (0x428250, rebuilt) with the limit 1, and the result is negated: true when the player has no such object. The original's eax
   is exactly 0 or 1 (neg al / sbb / inc), so the result is returned as a bool here and widened by the thunk. */
bool CC_CDECL CGameScriptManager::PlayerHasNoListedBuilding(int player)
{
    const uint8_t reached = static_cast<uint8_t>(game::buildings::CBuildingLists::Instance().ReachedFlaggedCount(player, 1));
    return reached == 0;
}

/* the entry of the name table of 0x484B90: the value, then the name (a pointer), eight bytes per entry */
namespace {
struct NameTableEntry {
    int32_t     value; /* +0 */
    const char *name;  /* +4 */
};
static_assert(sizeof(NameTableEntry) == 8, "a name table entry is eight bytes");
}

/* 0x484B90 (cdecl, one argument (the name); ret 0): the entries of the table at 0x5CC9D8 are compared in order (the name is
   compared byte by byte up to its terminator, with each entry's name). The first equal entry gives its value; with no equal
   entry, or a null or empty name, the result is 0xEFC. The table holds 0xEFC entries (0x5CC9D8 .. 0x5D41BC): the original's two
   loops are one loop over the contiguous entries. */
int CC_CDECL CGameScriptManager::LookupNameValue(const char *name)
{
    static constexpr unsigned kNotFound = 0xEFCu;
    static constexpr unsigned kEntries = 0xEFCu;
    if (name == nullptr || *name == '\0')
        return static_cast<int>(kNotFound);
    const NameTableEntry *table = reinterpret_cast<const NameTableEntry *>(static_cast<uintptr_t>(0x005CC9D8u));
    for (unsigned i = 0; i < kEntries; i++) {
        const char *a = name;
        const char *b = table[i].name;
        while (*a == *b && *a != '\0') {
            a++;
            b++;
        }
        if (*a == *b)
            return table[i].value;
    }
    return static_cast<int>(kNotFound);
}

/* 0x4850B0 (cdecl, no arguments; ret 0): every player (1 .. the count at 0x8076D0) whose state flag is odd, and for whom
   0x485090 (the building lists 0x428250 with limit 1, negated) answers nonzero, gets its first dword changed to
   ((x - 0x536034CF) | 1) + 0x536034CF, and the event 0x38 (the player, 0) is sent. The name is a guess from the use.
   The count is read once. The EH frame of the original is not reproduced (no catch block). */
void CC_CDECL CGameScriptManager::SendPlayerStateEvents()
{
    const int count = game::PlayerTeams::HighestPlayer();
    for (int i = 1; i <= count; i++) {
        uint8_t *rec = PlayerRecord(static_cast<uint32_t>(i));
        if (((static_cast<uint32_t>(*rec) - 1u) & 1u) != 0)  /* the flag is even: skip */
            continue;
        if (!PlayerHasNoListedBuilding(i))
            continue;
        uint32_t *head = reinterpret_cast<uint32_t *>(rec);
        *head = ((*head - 0x536034CFu) | 1u) + 0x536034CFu;
        engine::CEvn_Event ev(0x38, static_cast<unsigned>(i), 0);
        engine::IEventEngine::Current()->SendAMessage(ev);
    }
}

/* 0x485230 (cdecl, two arguments: two name pointers, 0 in the idle step; ret 0, the caller pops them; the result is al):
   the victory check of the teams. Each name is looked up by 0x484B90 (a value, or 0xEFC when unknown: that is 0); the
   packed pair (second << 16 | first) is the event's lParam. Every team (1 .. the count at 0x8076D4) counts its players
   with an even state flag (outPlayers); a team with only such players (or none) is "out" (outTeams), any other team is the
   winner (the last one). A winner and outTeams == count at 0x8076CC - 1 sends the event 0x37 (winner, packed) and sets the
   result. Else the object at 0x65F01C (virtual slot 4 must answer true; slot 10 with a player answers whether that player
   is skipped) decides the all-out event 0x37 (0, packed): it is sent when every player (count at 0x7D207C) is out.
   Without the winner event the result is false. The name is a guess. The EH frame of the original is not reproduced. */
bool CC_CDECL CGameScriptManager::CheckVictory(const char *a, const char *b)
{
    const int first = LookupNameValue(a);
    const int second = LookupNameValue(b);
    const uint32_t idA = first != 0xEFC ? static_cast<uint32_t>(first) : 0u;
    const uint32_t idB = second != 0xEFC ? static_cast<uint32_t>(second) : 0u;
    const uint32_t packed = (idB << 16) | idA;

    int outPlayers = 0;
    int outTeams = 0;
    int winner = 0;
    const int teamCount = ::game::PlayerTeams::LastTeam();
    for (int team = 1; team <= teamCount; team++) {
        bool allOut = true;
        for (const uint32_t *slot = TeamPlayers(team); *slot != 0; slot++) {
            const uint32_t out = (static_cast<uint32_t>(*PlayerRecord(*slot)) - 1u) & 1u; /* 1 when the flag is even */
            allOut = allOut && out != 0;
            outPlayers += static_cast<int>(out);
        }
        if (allOut)
            outTeams++;
        else
            winner = team;
    }

    bool result = false;
    bool checkAllOut = false;
    bool sendAllOut = false;
    if (winner != 0 && outTeams == ::game::PlayerTeams::TeamsWithPlayers() - 1) {
        engine::CEvn_Event ev(0x37, static_cast<unsigned>(winner), packed);
        engine::IEventEngine::Current()->SendAMessage(ev);
        result = true;
        checkAllOut = true;
    } else {
        game::ai::CAIMain *obj = game::ai::CAIMain::Current();
        if (!obj->CallIsActive()) {
            checkAllOut = true;
        } else {
            const int n = game::CPlayerManager::NumPlayers();
            sendAllOut = true;
            for (int i = 1; i <= n; i++) {
                obj = game::ai::CAIMain::Current(); /* read again for every call, as the original */
                if (obj->CallHasPlayer(i))
                    continue;
                if (((static_cast<uint32_t>(*PlayerRecord(static_cast<uint32_t>(i))) - 1u) & 1u) == 0) {
                    checkAllOut = true; /* the flag is odd */
                    sendAllOut = false;
                    break;
                }
            }
        }
    }

    if (checkAllOut) {
        if (outPlayers == game::CPlayerManager::NumPlayers())
            sendAllOut = true;
        else
            return result;
    }
    if (sendAllOut) {
        engine::CEvn_Event ev(0x37, 0, packed);
        engine::IEventEngine::Current()->SendAMessage(ev);
        return true;
    }
    return result;
}

/* 0x485460 (cdecl, no arguments; ret 0): the idle step: the player state events (0x4850B0), then the victory check
   (0x485230, the result is not used here) */
void CC_CDECL CGameScriptManager::ScriptIdle()
{
    SendPlayerStateEvents();
    CheckVictory(NULL, NULL);
}

/* hook thunks of 0x4850B0 and 0x485230 (file scope) */
void CC_CDECL S4R_CGameScriptManager_SendPlayerStateEvents()
{
    game::script::CGameScriptManager::SendPlayerStateEvents();
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

bool CC_CDECL S4R_CGameScriptManager_CheckVictory(const char *a, const char *b)
{
    const bool result = game::script::CGameScriptManager::CheckVictory(a, b);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x485090 (cdecl, one argument; ret 0): the thunk; the result is 0 or 1 in the whole eax */
int CC_CDECL S4R_CGameScriptManager_PlayerHasNoListedBuilding(int player)
{
    const int result = game::script::CGameScriptManager::PlayerHasNoListedBuilding(player) ? 1 : 0;
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x484B90 (cdecl, one argument; ret 0): the thunk of LookupNameValue */
int CC_CDECL S4R_CGameScriptManager_LookupNameValue(const char *name)
{
    const int result = game::script::CGameScriptManager::LookupNameValue(name);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_CGameScriptManager_RunBuffer(game::script::CGameScriptManager *self)
{
    self->RunBuffer();
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

/* 0x47DA40 (thiscall, no arguments; ret 0): the thunk of RegisterFunctions */
void CC_THISCALL S4R_CGameScriptManager_RegisterFunctions(game::script::CGameScriptManager *self)
{
    self->RegisterFunctions();
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

/* 0x47DAB0 (thiscall, no arguments; ret 0): the thunk of CallNewGame (the body was rebuilt before) */
void CC_THISCALL S4R_CGameScriptManager_CallNewGame(game::script::CGameScriptManager *self)
{
    self->CallNewGame();
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

/* 0x47D910 (thiscall, no arguments; ret 0): the thunk of ClearHandlers; the body is a plain ret */
void CC_THISCALL S4R_CGameScriptManager_ClearHandlers(game::script::CGameScriptManager *self)
{
    self->ClearHandlers();
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

/* 0x47D7D0 (thiscall, no arguments; ret 0): the thunk of the destructor (not the deleting one) */
void CC_THISCALL S4R_CGameScriptManager_Dtor(game::script::CGameScriptManager *self)
{
    self->game::script::CGameScriptManager::~CGameScriptManager();
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

/* 0x47D9A0 (thiscall, two arguments; ret 8; the result is 0 or 1 in eax): the thunk of SetBuffer */
int CC_THISCALL S4R_CGameScriptManager_SetBuffer(game::script::CGameScriptManager *self, const void *data, unsigned size)
{
    return self->SetBuffer(data, size) ? 1 : 0;
}

/* 0x47EA20 (thiscall, one argument; ret 4): the thunk of LoadBody */
void CC_THISCALL S4R_CGameScriptManager_LoadBody(game::script::CGameScriptManager *self, void *s)
{
    self->LoadBody(s);
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

/* 0x47EAF0 (thiscall, one argument; ret 4): the thunk of SaveBody */
void CC_THISCALL S4R_CGameScriptManager_SaveBody(game::script::CGameScriptManager *self, void *s)
{
    self->SaveBody(s);
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

/* 0x47F100 (stdcall, three arguments; ret 0xC; the result is 0 or 1 in eax): the thunk of SLuaHolder::DoBuffer */
int CC_STDCALL game::script::S4R_SLuaHolder_DoBuffer(const void *data, unsigned size, const char *name)
{
    return game::script::SLuaHolder::DoBuffer(data, size, name);
}
