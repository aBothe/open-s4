/*
 * CAIMain.cpp - CAIMain (CAIMain.hpp), the AI manager at 0x7D8FE0. Rebuilt: the constructor (0x50AE30), the
 * destructor body (0x50ADE0), Start (slot 3, 0x50AED0), Stop (slot 5, 0x50AF40), IsActive (slot 4, 0x50AF30), the
 * tick (slot 6, 0x50AFC0), the player slots 7 to 10 (0x50B020, 0x50B050, 0x50B0A0, 0x50B0C0) and the player creator
 * (0x50AF80), the event (slot 11, 0x50B0F0). The save and load (slots 0 and 1) are in CAIMain_Save.cpp. The scheduler's
 * list helpers are in CAIScheduler.cpp and the agent base (the sub-object's dtor body) in CAIAgent.cpp. Still original:
 * the scheduler's constructor, Init and tick, and the player objects' slots.
 */
#include "s4.h"
#include "game/ai/CAIMain.hpp"
#include "game/ai/CAIAgent.hpp"
#include "game/ai/CAIAgentEvaluation.hpp"
#include "util/CTraceRing.hpp"
using game::ai::CAIAgent;
using game::ai::CAIMain;

#define g_playerCount  GAME_VAR(int, 0x007D207C)       /* number of players (the AI loop runs over them) */
#define g_pTraceRing   GAME_VAR(util::CTraceRing *, 0x0065D588)  /* the sync trace ring (CTraceRing.hpp) */
#define g_aiTickValue  GAME_VAR(int, 0x007D8950)       /* written by 0x5085E0 from the object at [0xA32A04] + 0x20 */

/* vtables: the interface IAIMain is stored first by the constructor, the class's own vtable last */
#define AI_VTABLE_IAIMAIN ((const void *)0x005F6668)
#define AI_VTABLE_CAIMAIN ((const void *)0x005F6628)

/* the static objects the manager's parts are built on (their classes are not rebuilt) */
#define AI_OBJ_7D8978 ((void *)0x007D8978)             /* the constructor's sub-object argument; Start, Stop helpers */
#define AI_OBJ_7D8C90 ((void *)0x007D8C90)
#define AI_OBJ_805F48 ((void *)0x00805F48)

/* original helpers called by the rebuilt code (addresses; the stack cleanup is from tools\rets.py) */
#define FUN_005031B0_SchedulerCtor ((void (CC_THISCALL *)(void *))0x005031B0)                 /* ret 0 */
#define FUN_00503240_SchedulerInit ((void (CC_THISCALL *)(void *, void *, int, int, int))0x00503240) /* ret 0x10 */
#define FUN_005031F0_SchedulerDtor ((void (CC_THISCALL *)(void *))0x005031F0)                 /* ret 0 */
#define FUN_0050AA80_Start7D8978    ((void (CC_THISCALL *)(void *))0x0050AA80)                 /* ret 0: Start's part on 0x7D8978 */
#define FUN_0050AAA0_Init7D8978    ((void (CC_THISCALL *)(void *))0x0050AAA0)                 /* ret 0: the creator's part (via 0x50AF70) */
#define FUN_0050AC10_Init7D8C90    ((void (CC_THISCALL *)(void *))0x0050AC10)                 /* ret 0 */
#define FUN_0050F590_Init805F48    ((void (CC_THISCALL *)(void *))0x0050F590)                 /* ret 0 */
#define FUN_00508590_Start         ((void (CC_CDECL *)(void))0x00508590)                      /* ret 0 */
#define FUN_0050E280_Start         ((void (CC_CDECL *)(void))0x0050E280)                      /* ret 0 */
#define FUN_00515010_Start         ((void (CC_CDECL *)(void))0x00515010)                      /* ret 0 */
#define FUN_00508FF0_Start         ((void (CC_CDECL *)(void))0x00508FF0)                      /* ret 0 (a machine id check) */
#define FUN_00515030_Stop          ((void (CC_CDECL *)(void))0x00515030)                      /* ret 0 */
#define FUN_0050E880_Stop          ((void (CC_CDECL *)(void))0x0050E880)                      /* ret 0 */
#define FUN_005085C0_Stop          ((void (CC_CDECL *)(void))0x005085C0)                      /* ret 0 */
#define FUN_0050C740_CreatePlayer  ((void *(CC_CDECL *)(int, void *))0x0050C740)              /* ret 0: (player, arg) */
#define FUN_005085E0_SetTickValue ((void (CC_CDECL *)(void))0x005085E0)  /* ret 0: g_aiTickValue = [[0xA32A04] + 0x20] */
#define FUN_0050E890_Step         ((void (CC_CDECL *)(void))0x0050E890)  /* ret 0 */
#define FUN_005153F0_Step         ((void (CC_CDECL *)(void))0x005153F0)  /* ret 0 */

/* 0x50AE30 (ret 0): the constructor (thiscall, returns this in eax). The interface vtable is stored first, then the
   scheduler and the sub-object are built, then the class vtable, the active flag and the flags are cleared. */
CAIMain *CC_THISCALL S4R_CAIMain_Ctor(CAIMain *self)
{
    self->vtable = AI_VTABLE_IAIMAIN;
    FUN_005031B0_SchedulerCtor(self->Scheduler());
    S4R_CAIAgentEvaluation_Ctor(&self->evaluation, AI_OBJ_7D8978);   /* the evaluation sub-object (0x505440, rebuilt) */
    FUN_00503240_SchedulerInit(self->Scheduler(), self->SubObject(), 0x0F, 0x100, 8);
    self->vtable = AI_VTABLE_CAIMAIN;
    self->active = 0;
    self->flags = 0;
    return self;
}

/* 0x50ADE0 (ret 0): the destructor body, run at exit (the static's atexit entry 0x50ADD0). The sub-object and the
   scheduler are destroyed; the vtable is not changed. */
void CC_THISCALL S4R_CAIMain_DtorBody(CAIMain *self)
{
    S4R_CAIAgent_DtorBody(self->SubObject());   /* the sub-object's base body (0x5030F0), as the original's chain does */
    FUN_005031F0_SchedulerDtor(self->Scheduler());
    __asm__ __volatile__("" ::: "memory");   /* keeps the ret 0 here (no tail jump to the scheduler's destructor) */
}

/* 0x50AED0 (ret 0): slot 3, Start. Stops a running manager, clears the players, starts the parts and sets the
   active flag (+4) and the evaluation sub-object's index (+0x80, set to 1). The flags (+8) are not cleared here (Stop
   removes the players). */
void CC_THISCALL S4R_CAIMain_Start(CAIMain *self)
{
    S4R_CAIMain_Stop(self);
    for (int i = 0; i < 9; i++)
        self->players[i] = nullptr;
    FUN_0050AA80_Start7D8978(AI_OBJ_7D8978);
    FUN_0050AC10_Init7D8C90(AI_OBJ_7D8C90);
    FUN_0050F590_Init805F48(AI_OBJ_805F48);
    FUN_00508590_Start();
    FUN_0050E280_Start();
    FUN_00515010_Start();
    self->evaluation.index = 1;   /* the evaluation sub-object's index (the byte the original reads as "started" is this one) */
    self->active = 1;
    FUN_00508FF0_Start();
    __asm__ __volatile__("" ::: "memory");   /* keeps the ret 0 here (no tail jump) */
}

/* 0x50AF40 (ret 0): slot 5, Stop. When the manager is active: all players are removed (slot 9), the parts stop,
   and the active flag is cleared. */
void CC_THISCALL S4R_CAIMain_Stop(CAIMain *self)
{
    if (!self->active)
        return;
    S4R_CAIMain_RemoveAllPlayers(self);
    FUN_00515030_Stop();
    FUN_0050E880_Stop();
    FUN_005085C0_Stop();
    self->active = 0;
}

/* 0x50AF30 (ret 0): slot 4, the active flag (0 or 1) */
bool CC_THISCALL S4R_CAIMain_IsActive(CAIMain *self)
{
    return self->active != 0;
}

/* 0x50AF80 (ret 8): the player's object (creator, thiscall with the player and the arg). The arg is the load
   stream, or 0 when a player is added at run time. The first player of the manager also starts the 0x7D8978 part
   (0x50AF70, a thunk that sets ecx and jumps to 0x50AAA0). The object (0x50C740, cdecl (player, arg), not
   rebuilt) is stored in players[player] and the player's bit is set in flags. */
void CC_THISCALL S4R_CAIMain_CreatePlayer(CAIMain *self, int player, void *arg)
{
    if (self->flags == 0)
        FUN_0050AAA0_Init7D8978(AI_OBJ_7D8978);
    void *obj = FUN_0050C740_CreatePlayer(player, arg);
    self->players[player] = obj;
    self->flags |= 1u << player;
}

/* 0x50AFC0 (ret 0): the AI tick. The eco and scheduler steps run only when a player has an AI object (flags != 0). */
void CC_THISCALL S4R_CAIMain_Update(CAIMain *self)
{
    FUN_005085E0_SetTickValue();
    FUN_0050E890_Step();
    if (self->flags == 0)
        return;
    int tick = g_aiTickValue;
    FUN_005153F0_Step();
    /* the scheduler's slot 1 (0x5033A0, ret 8) with the tick and 0x1FF */
    void *sched = self->Scheduler();
    ((void (CC_THISCALL *)(void *, int, int))VFUNC(sched, 1))(sched, tick, 0x1FF);
    /* each player's AI object, slot 1 (stdcall, ret 4, the object as its only argument) */
    int count = g_playerCount;
    for (int i = 0; i < count; i++) {
        void *obj = self->players[1 + i];
        if (obj)
            ((void (CC_STDCALL *)(void *))VFUNC(obj, 1))(obj);
    }
}

/* 0x50B020 (ret 4): slot 7, an AI player takes over (player 1..8). Creates the player's object when it has none. */
void CC_THISCALL S4R_CAIMain_PlayerAdded(CAIMain *self, int player)
{
    if (!self->active)
        return;
    if ((unsigned)(player - 1) > 7)
        return;
    if (self->players[player] == nullptr)
        S4R_CAIMain_CreatePlayer(self, player, nullptr);
}

/* 0x50B050 (ret 4): slot 8, a player leaves (player 1..8). Deletes its object through slot 0 (the deleting
   destructor, stdcall), clears the slot and the player's bit in flags. */
void CC_THISCALL S4R_CAIMain_PlayerRemoved(CAIMain *self, int player)
{
    if (!self->active)
        return;
    if ((unsigned)(player - 1) > 7)
        return;
    void *obj = self->players[player];
    if (!obj)
        return;
    ((void (CC_STDCALL *)(void *))VFUNC(obj, 0))(obj);
    self->players[player] = nullptr;
    self->flags &= ~(1u << player);
}

/* 0x50B0A0 (ret 0): slot 9, PlayerRemoved for the players 1..8 (through slot 8, as the original) */
void CC_THISCALL S4R_CAIMain_RemoveAllPlayers(CAIMain *self)
{
    for (int player = 1; player <= 8; player++)
        ((void (CC_THISCALL *)(void *, int))VFUNC(self, 8))(self, player);
}

/* 0x50B0C0 (ret 4): slot 10, the manager is active and the player (1..8) has an AI object */
bool CC_THISCALL S4R_CAIMain_HasPlayer(CAIMain *self, int player)
{
    if (!self->active)
        return false;
    if ((unsigned)(player - 1) > 7)
        return false;
    return self->players[player] != nullptr;
}

/* Event (slot 11, 0x50B0F0, ret 0x10): the event call of the GUI, the eco sectors and the roles. Arguments: the type, and
   a, b, c (the original's names). The event is first written to the trace ring (the trace of AI events, on while the ring's
   next index is not negative). Then the type selects a group (the byte table at 0x50B220 and the jump table at 0x50B208 of
   the original; the groups are written here as cases):
     - types 0, 1, 12: nothing more;
     - type 2: 0x50E9A0(a & 0xFFFF, a >> 16 (signed), b, c), nothing more;
     - types 3, 19: 0x515490(b), then the broadcast;
     - types 4, 5, 6, 17, 18, 22, 23, 24: 0x515490(b), then the broadcast when a == 9, else the player a;
     - types 7-11, 13-16, 20, 21, 25-28: the broadcast when a == 9, else the player a;
     - type 29: 0x50EAC0(a, b, c != 0), then the broadcast;
     - any other type (also above 29): the broadcast.
   The player a (a call on players[a] when a is 1..8 and the object exists) and the broadcast (every player 1..count with
   count = 0x7D207C, its object's call) call the AI player's event 0x50C520 (thiscall, ret 0x10: type, a, b, c). Bug of the
   original kept: types 0, 1 and 12 are only traced, they never reach a player (see BUGS.md). */
#define FUN_0050E9A0_Event  ((void (CC_CDECL *)(int, int, int, int))0x0050E9A0)  /* ret 0: (lo, hi of a, b, c) */
#define FUN_00515490_Event  ((void (CC_CDECL *)(int))0x00515490)                   /* ret 0: (b) */
#define FUN_0050EAC0_Event  ((void (CC_CDECL *)(int, int, int))0x0050EAC0)        /* ret 0: (a, b, flag) */
#define FUN_0050C520_PlayerEvent ((void (CC_THISCALL *)(void *, int, int, int, int))0x0050C520) /* ret 0x10: the player's object */

static void AIEventToPlayer(CAIMain *self, int type, int a, int b, int c)
{
    if ((unsigned)(a - 1) > 7)
        return;
    void *obj = self->players[a];
    if (obj)
        FUN_0050C520_PlayerEvent(obj, type, a, b, c);
}

static void AIEventBroadcast(CAIMain *self, int type, int a, int b, int c)
{
    int count = g_playerCount;
    for (int i = 1; i <= count; i++) {
        void *obj = self->players[i];
        if (obj)
            FUN_0050C520_PlayerEvent(obj, type, a, b, c);
    }
}

void CC_THISCALL S4R_CAIMain_Event(CAIMain *self, int type, int a, int b, int c)
{
    util::CTraceRing *ring = g_pTraceRing;
    if (ring->next >= 0) {
        int i = ring->next;
        ring->next = (i + 1) & 0x7FF;
        util::STraceEntry *e = &ring->entries[i];
        e->format = (const char *)0x0065F050;   /* 'CAIMain::PostAIEvent(): type %i, data %i, %i, %i' */
        e->a = (unsigned)type;
        e->b = (unsigned)a;
        e->c = (unsigned)b;
        e->d = (unsigned)c;
    }
    switch (type) {
    case 0: case 1: case 12:
        return;
    case 2:
        FUN_0050E9A0_Event(a & 0xFFFF, a >> 16, b, c);
        return;
    case 3: case 19:
        FUN_00515490_Event(b);
        AIEventBroadcast(self, type, a, b, c);
        return;
    case 4: case 5: case 6: case 17: case 18: case 22: case 23: case 24:
        FUN_00515490_Event(b);
        if (a == 9)
            AIEventBroadcast(self, type, a, b, c);
        else
            AIEventToPlayer(self, type, a, b, c);
        return;
    case 7: case 8: case 9: case 10: case 11: case 13: case 14: case 15: case 16:
    case 20: case 21: case 25: case 26: case 27: case 28:
        if (a == 9)
            AIEventBroadcast(self, type, a, b, c);
        else
            AIEventToPlayer(self, type, a, b, c);
        return;
    case 29:
        FUN_0050EAC0_Event(a, b, c != 0);
        AIEventBroadcast(self, type, a, b, c);
        return;
    default:
        AIEventBroadcast(self, type, a, b, c);
        return;
    }
}

/* the named methods call the original entries: the DLL patches each entry to the rebuilt function (or leaves it
   original with S4REBUILD_SKIP), so the callers behave as they did through the vtable */
void CAIMain::Start()
{
    ((void (CC_THISCALL *)(void *))0x0050AED0)(this);
}

void CAIMain::Stop()
{
    ((void (CC_THISCALL *)(void *))0x0050AF40)(this);
}

void CAIMain::Update()
{
    ((void (CC_THISCALL *)(void *))0x0050AFC0)(this);
}

void CAIMain::PlayerAdded(int player)
{
    ((void (CC_THISCALL *)(void *, int))0x0050B020)(this, player);
}

void CAIMain::PlayerRemoved(int player)
{
    ((void (CC_THISCALL *)(void *, int))0x0050B050)(this, player);
}

void CAIMain::RemoveAllPlayers()
{
    ((void (CC_THISCALL *)(void *))0x0050B0A0)(this);
}

bool CAIMain::HasPlayer(int player)
{
    return ((char (CC_THISCALL *)(void *, int))0x0050B0C0)(this, player) != 0;
}

bool CAIMain::IsActive()
{
    return ((char (CC_THISCALL *)(void *))0x0050AF30)(this) != 0;
}

void CAIMain::CreatePlayer(int player, void *arg)
{
    ((void (CC_THISCALL *)(void *, int, void *))0x0050AF80)(this, player, arg);
}

/* slot 11 (0x50B0F0, ret 0x10, rebuilt as S4R_CAIMain_Event): the event call; the eco sector manager and the roles send
   their events here */
void CAIMain::Event(int code, int a, int b, int c)
{
    ((void (CC_THISCALL *)(void *, int, int, int, int))VFUNC(this, 11))(this, code, a, b, c);
}
