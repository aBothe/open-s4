/*
 * CAIMain.cpp - CAIMain (CAIMain.hpp), the AI manager at 0x7D8FE0: its tick (Update, 0x50AFC0) and the two player
 * slots (PlayerAdded 0x50B020, PlayerRemoved 0x50B050). The other slots (IsActive 0x50AF30, Stop 0x50AF40, the event
 * 0x50B0F0) and the constructor (0x50AE30) stay original.
 */
#include "s4.h"
#include "game/ai/CAIMain.hpp"
using game::ai::CAIMain;

#define g_playerCount  GAME_VAR(int, 0x007D207C)       /* number of players (the AI loop runs over them) */
#define g_aiTickValue  GAME_VAR(int, 0x007D8950)       /* written by 0x5085E0 from the object at [0xA32A04] + 0x20 */

/* original helpers called by the rebuilt code (their addresses; the stack cleanup is from tools\rets.py) */
#define FUN_005085E0_SetTickValue ((void (CC_CDECL *)(void))0x005085E0)  /* ret 0: g_aiTickValue = [[0xA32A04] + 0x20] */
#define FUN_0050E890_Step         ((void (CC_CDECL *)(void))0x0050E890)  /* ret 0 */
#define FUN_005153F0_Step         ((void (CC_CDECL *)(void))0x005153F0)  /* ret 0 */
#define FUN_0050AF80_CreatePlayer ((void (CC_THISCALL *)(void *, int, int))0x0050AF80)  /* ret 8: this, player, flag 0 */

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
        FUN_0050AF80_CreatePlayer(self, player, 0);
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

/* the named methods call the original entries: the DLL patches each entry to the rebuilt function (or leaves it
   original with S4REBUILD_SKIP), so the callers behave as they did through the vtable */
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

/* slot 4 (0x50AF30, ret 0): the active flag */
bool CAIMain::IsActive()
{
    return ((char (CC_THISCALL *)(void *))VFUNC(this, 4))(this) != 0;
}

/* slot 11 (0x50B0F0, ret 0x10): the event call; the eco sector manager and the roles send their GUI events here */
void CAIMain::Event(int code, int a, int b, int c)
{
    ((void (CC_THISCALL *)(void *, int, int, int, int))VFUNC(this, 11))(this, code, a, b, c);
}
