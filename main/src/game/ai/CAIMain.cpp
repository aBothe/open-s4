/**
 * @file CAIMain.cpp
 * @brief CAIMain
 * @details
 *   `src/game/ai/CAIMain.cpp` (with `CAIMain.hpp`)
 *   the AI manager, the static object at 0x7D8FE0 (`g_pAI` at 0x65F01C holds its address; `CAIMain::Current()`, `Instance()`, namespace game::ai). Rebuilt: the constructor (0x50AE30: the interface vtable 0x5F6668 first, then the scheduler and the sub-object at +0x5C, then the class vtable 0x5F6628), the destructor body (0x50ADE0, run at the game's exit), Start (slot 3, 0x50AED0), Stop (slot 5, 0x50AF40), IsActive (slot 4, 0x50AF30), the tick Update (slot 6, 0x50AFC0), PlayerAdded (slot 7, 0x50B020), PlayerRemoved (slot 8, 0x50B050: deletes the player's object through slot 0 and clears its bit), RemoveAllPlayers (slot 9, 0x50B0A0), HasPlayer (slot 10, 0x50B0C0) and CreatePlayer (0x50AF80: the player's object from 0x50C740; its second argument is the load stream, or 0). The logic is in the members of CAIMain; each `S4R_CAIMain_*` hook entry is a thin thunk to its member (the callers' named methods run the members directly). The event (slot 11, 0x50B0F0; used by the eco sector manager and the pioneer role) is rebuilt too: the trace entry, then the switch over the event types (the byte table 0x50B220 and the jump table 0x50B208 written as cases), the player route and the broadcast; its callees 0x515490, 0x50EAC0 and the player's event 0x50C520 stay original (the boundary of the event). The load (slot 0, 0x50B240) and the save (slot 1, 0x50B320) are rebuilt in `CAIMain_Save.cpp` (the same stream calls in the same order; the load calls Start before it checks the version id, as the original does). The scheduler (`CAIScheduler.cpp`) and the agent base (`CAIAgent.cpp`) are rows of their own below; the evaluation sub-object (CAIAgentEvaluation, a member at +0x5C, rebuilt in `CAIAgentEvaluation.cpp`: its constructor 0x505440 is called by the rebuilt constructor directly) has its index at +0x80, which Start sets to 1 (the row of the earlier "started" flag, now withdrawn: BUGS.md 108), and the base body 0x5030F0 (`S4R_CAIAgent_DtorBody`) is called through the agent base. Still original, the boundary: the calls 0x50C740, 0x508590, 0x515010, 0x508FF0, 0x515030, 0x5085C0, 0x5085E0, 0x50E890, 0x5153F0 (the static objects 0x7D8978, 0x7D8C90 and 0x805F48 are `CAIEvaluationTable`, `CAIAreaTable` and `CAIPlayerSlotTable`, rebuilt with their reset, load and save; the evaluation of one player, 0x50A4E0, stays original), and the player objects' slots 0 and 1 (0x50C890, 0x50D4C0). Checked: checkrets (0 mismatches); the Romans 1 seed trace identical with the eight new hooks left out (7 of 7 lines); the mutation of CreatePlayer (no bit set in flags) changes all 7 lines; the mutation of IsActive (always false) changes no line; temporary logs in the game showed Start, Stop, CreatePlayer, RemoveAllPlayers, HasPlayer, IsActive and the destructor body running; the random map runs. Event (checked 2026-12-10): the Romans 1 seed trace identical with the event hook left out (7 of 7 lines); the mutation of the player route (no call) changed no seed line, so the seed trace does not see it; in game, Romans 1 ran the types 12 (no-op, about 12,800 calls in 5 s), 13 and 22 (the player route; player 2 has an AI object), with 1133 of 1133 installed and no exceptions; random-map.ps1 went through. Save and load (checked 2026-12-10): the Romans 1 seed trace identical with the two hooks left out (7 of 7 lines; the seed run does not save or load). Save format: the AI chunk (0x96, 9004 bytes, dumped with a temporary log in WriteObjectChunk, removed again) of the rebuilt save is byte-identical to the chunk of an original run with the save hook left out; two original runs differ in 58 of 282 dump lines (the noise floor: random numbers and time). Cross-loads: the rebuilt save loads in the original (`loadtest.ps1 -Save saveR -Original`, the in-game screen shows); the original's save loads in the rebuilt game (log: loading save, start screens GUI set loaded, no failure line; the screen shows the mission). Earlier load run: the first rebuilt load skipped the 0xA5901030 tag read and failed with "It was not possible to start the game"; fixed and checked with the loads above. Romans 1 menu run: 1135 of 1135 installed, the mission starts, no exception line; random-map.ps1 went through. Not run: a mutation of the save or load (the seed does not reach them), the error path of the load (a bad version id). Not run: the branches of types 2, 3, 19, 29 and the broadcast (with a == 9 or other types). Earlier checks: the creator ran once in the run (its caller, PlayerAdded or the load, was not separated); PlayerAdded was not logged on its own
 */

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
#include "game/ai/CAIResourceMap.hpp"
#include "game/ai/CAIAreaTable.hpp"
#include "game/ai/CAIEvaluationTable.hpp"
#include "game/ai/CAIPlayerSlotTable.hpp"
#include "game/ai/agents/CAIAgent.hpp"
#include "game/ai/agents/CAIAgentEvaluation.hpp"
#include "game/CGameClock.hpp"
#include "util/CTraceRing.hpp"
#include "game/ai/AIConstants.hpp"
#include "game/map/MapSector.hpp"
#include "game/ai/agents/CAIScheduler.hpp"
using game::ai::agents::CAIAgent;
using game::ai::CAIMain;

#define g_playerCount  GAME_VAR(int, 0x007D207C)       /* number of players (the AI loop runs over them) */
/* the sync trace ring (CTraceRing) and the AI's game tick (AI_GAME_TICK, written by 0x5085E0 from the object at
   [0xA32A04] + 0x20) are in AIConstants.hpp */

/* vtables: the interface IAIMain is stored first by the constructor, the class's own vtable last */
#define AI_VTABLE_IAIMAIN ((const void *)0x005F6668)
#define AI_VTABLE_CAIMAIN ((const void *)0x005F6628)

/* the static objects the manager's parts are built on (their classes are not rebuilt) */
#define AI_OBJ_7D8978 ((void *)0x007D8978)             /* the constructor's sub-object argument; Start, Stop helpers */

/* original helpers called by the rebuilt code (addresses; the stack cleanup is from tools\rets.py) */
#define FUN_005031B0_SchedulerCtor ((void (CC_THISCALL *)(void *))0x005031B0)                 /* ret 0 */
#define FUN_00503240_SchedulerInit ((void (CC_THISCALL *)(void *, void *, int, int, int))0x00503240) /* ret 0x10 */
#define FUN_00508590_Start         ((void (CC_CDECL *)(void))0x00508590)                      /* ret 0 */
#define FUN_00515010_Start         ((void (CC_CDECL *)(void))0x00515010)                      /* ret 0 */
#define FUN_00508FF0_Start         ((void (CC_CDECL *)(void))0x00508FF0)                      /* ret 0 (a machine id check) */
#define FUN_00515030_Stop          ((void (CC_CDECL *)(void))0x00515030)                      /* ret 0 */
#define FUN_0050C740_CreatePlayer  ((void *(CC_CDECL *)(int, void *))0x0050C740)              /* ret 0: (player, arg) */
#define FUN_0050E890_Step         ((void (CC_CDECL *)(void))0x0050E890)  /* ret 0 */
#define FUN_005153F0_Step         ((void (CC_CDECL *)(void))0x005153F0)  /* ret 0 */

namespace game::ai {

/* 0x50AE30 (ret 0): the constructor (thiscall, returns this in eax). The interface vtable is stored first, then the
   scheduler and the sub-object are built, then the class vtable, the active flag and the flags are cleared. */
CAIMain *CAIMain::Construct()
{
    this->vtable = AI_VTABLE_IAIMAIN;
    FUN_005031B0_SchedulerCtor(this->Scheduler());
    S4R_CAIAgentEvaluation_Ctor(&this->evaluation, AI_OBJ_7D8978);   /* the evaluation sub-object (0x505440, rebuilt) */
    FUN_00503240_SchedulerInit(this->Scheduler(), this->SubObject(), 0x0F, 0x100, 8);
    this->vtable = AI_VTABLE_CAIMAIN;
    this->active = 0;
    this->flags = 0;
    return this;
}

/* 0x50ADE0 (ret 0): the destructor body, run at exit (the static's atexit entry 0x50ADD0). The sub-object and the
   scheduler are destroyed; the vtable is not changed. */
void CAIMain::DtorBody()
{
    S4R_CAIAgent_DtorBody(this->SubObject());   /* the sub-object's base body (0x5030F0), as the original's chain does */
    S4R_CAIScheduler_DtorBody(reinterpret_cast<game::ai::agents::CAIScheduler *>(this->Scheduler()));
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0 here (no tail jump to the scheduler's destructor) */
}

/* 0x50AED0 (ret 0): slot 3, Start. Stops a running manager, clears the players, starts the parts and sets the
   active flag (+4) and the evaluation sub-object's index (+0x80, set to 1). The flags (+8) are not cleared here (Stop
   removes the players). */
void CAIMain::Start()
{
    Stop();
    for (int i = 0; i < 9; i++)
        this->players[i] = nullptr;
    CAIEvaluationTable::Instance().Reset();
    CAIAreaTable::Instance().Reset();
    CAIPlayerSlotTable::Instance().Reset();
    FUN_00508590_Start();
    CAIResourceMap::Init();
    FUN_00515010_Start();
    this->evaluation.index = 1;   /* the evaluation sub-object's index (the byte the original reads as "started" is this one) */
    this->active = 1;
    FUN_00508FF0_Start();
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0 here (no tail jump) */
}

/* 0x5085C0 (cdecl, ret 0): clears the globals of the part that 0x508590 starts, in the original's order: the random
   generator pointer (0x7D894C), the game tick (0x7D8950), the map width (0x7D8948) */
void CAIMain::StopPartGlobals()
{
    GAME_VAR(void *, 0x007D894C) = nullptr;
    AI_GAME_TICK = 0;
    GAME_VAR(int32_t, 0x007D8948) = 0;
}

/* 0x508590 (cdecl, ret 0): the start half of the part. The object pointer at 0xA32A04 is read first, then the width at
   0x6829A8 is stored at 0x7D8948, the object's +0x4C at 0x7D894C, and 0 at 0x7D8950 (the tick) and 0x7D8940, in that order */
void CAIMain::StartPartGlobals()
{
    uint8_t *object = GAME_VAR(uint8_t *, 0x00A32A04);
    GAME_VAR(int32_t, 0x007D8948) = GAME_VAR(int32_t, 0x006829A8);
    GAME_VAR(uint8_t *, 0x007D894C) = object + 0x4C;
    AI_GAME_TICK = 0;
    GAME_VAR(uint32_t, 0x007D8940) = 0;
}

/* 0x5085E0 (cdecl, no arguments, ret 0): the game tick of the AI (0x7D8950) takes the dword at +0x20 of the clock object at
   0xA32A04 (the same read as CGameClock::Tick: the pointer is loaded, then the dword). Update calls it first. */
void CAIMain::SetTickValue()
{
    AI_GAME_TICK = static_cast<uint32_t>(game::CGameClock::Tick());
}

/* 0x50AF40 (ret 0): slot 5, Stop. When the manager is active: all players are removed (slot 9), the parts stop,
   and the active flag is cleared. */
void CAIMain::Stop()
{
    if (!this->active)
        return;
    RemoveAllPlayers();
    FUN_00515030_Stop();
    CAIResourceMap::Stop();
    StopPartGlobals();
    this->active = 0;
}

/* 0x50AF30 (ret 0): slot 4, the active flag (0 or 1) */
bool CAIMain::IsActive()
{
    return this->active != 0;
}

/* 0x50AF80 (ret 8): the player's object (creator, thiscall with the player and the arg). The arg is the load
   stream, or 0 when a player is added at run time. The first player of the manager also starts the 0x7D8978 part
   (0x50AF70, a thunk that sets ecx and jumps to 0x50AAA0). The object (0x50C740, cdecl (player, arg), not
   rebuilt) is stored in players[player] and the player's bit is set in flags. */
void CAIMain::CreatePlayer(int player, io::stream::CMemStream *arg)
{
    if (this->flags == 0)
        CAIEvaluationTable::Instance().EvaluateAll();
    void *obj = FUN_0050C740_CreatePlayer(player, arg);
    this->players[player] = obj;
    this->flags |= 1u << player;
}

/* 0x50AFC0 (ret 0): the AI tick. The eco and scheduler steps run only when a player has an AI object (flags != 0). */
void CAIMain::Update()
{
    SetTickValue();
    FUN_0050E890_Step();
    if (this->flags == 0)
        return;
    int tick = static_cast<int>(AI_GAME_TICK);
    FUN_005153F0_Step();
    /* the scheduler's slot 1 (0x5033A0, ret 8) with the tick and 0x1FF */
    void *sched = this->Scheduler();
    ((void (CC_THISCALL *)(void *, int, int))VFUNC(sched, 1))(sched, tick, 0x1FF);
    /* each player's AI object, slot 1 (stdcall, ret 4, the object as its only argument) */
    int count = g_playerCount;
    for (int i = 0; i < count; i++) {
        void *obj = this->players[1 + i];
        if (obj)
            ((void (CC_STDCALL *)(void *))VFUNC(obj, 1))(obj);
    }
}

/* 0x50B020 (ret 4): slot 7, an AI player takes over (player 1..8). Creates the player's object when it has none. */
void CAIMain::PlayerAdded(int player)
{
    if (!this->active)
        return;
    if ((unsigned)(player - 1) > 7)
        return;
    if (this->players[player] == nullptr)
        CreatePlayer(player, nullptr);
}

/* 0x50B050 (ret 4): slot 8, a player leaves (player 1..8). Deletes its object through slot 0 (the deleting
   destructor, stdcall), clears the slot and the player's bit in flags. */
void CAIMain::PlayerRemoved(int player)
{
    if (!this->active)
        return;
    if ((unsigned)(player - 1) > 7)
        return;
    void *obj = this->players[player];
    if (!obj)
        return;
    ((void (CC_STDCALL *)(void *))VFUNC(obj, 0))(obj);
    this->players[player] = nullptr;
    this->flags &= ~(1u << player);
}

/* 0x50B0A0 (ret 0): slot 9, PlayerRemoved for the players 1..8 (through slot 8, as the original) */
void CAIMain::RemoveAllPlayers()
{
    for (int player = 1; player <= 8; player++)
        ((void (CC_THISCALL *)(void *, int))VFUNC(this, 8))(this, player);
}

/* 0x50B0C0 (ret 4): slot 10, the manager is active and the player (1..8) has an AI object */
bool CAIMain::HasPlayer(int player)
{
    if (!this->active)
        return false;
    if ((unsigned)(player - 1) > 7)
        return false;
    return this->players[player] != nullptr;
}

} /* namespace game::ai */

/* Event (slot 11, 0x50B0F0, ret 0x10): the event call of the GUI, the eco sectors and the roles. Arguments: the type, and
   a, b, c (the original's names). The event is first written to the trace ring (the trace of AI events, on while the ring's
   next index is not negative). Then the type selects a group (the byte table at 0x50B220 and the jump table at 0x50B208 of
   the original; the groups are written here as cases):
     - types 0, 1, 12: nothing more;
     - type 2: TransferCellWeight(a & 0xFFFF, a >> 16 (signed), b, c), nothing more;
     - types 3, 19: 0x515490(b), then the broadcast;
     - types 4, 5, 6, 17, 18, 22, 23, 24: 0x515490(b), then the broadcast when a == 9, else the player a;
     - types 7-11, 13-16, 20, 21, 25-28: the broadcast when a == 9, else the player a;
     - type 29: 0x50EAC0(a, b, c != 0), then the broadcast;
     - any other type (also above 29): the broadcast.
   The player a (a call on players[a] when a is 1..8 and the object exists) and the broadcast (every player 1..count with
   count = 0x7D207C, its object's call) call the AI player's event 0x50C520 (thiscall, ret 0x10: type, a, b, c). Bug of the
   original kept: types 0, 1 and 12 are only traced, they never reach a player (see BUGS.md). */
#define FUN_0050E390_Cell ((void (CC_CDECL *)(int, int))0x0050E390)  /* ret 0: (cell x, cell y); not rebuilt yet */
#define FUN_0050E430_Cell ((void (CC_CDECL *)(int, int))0x0050E430)  /* ret 0: (cell x, cell y); not rebuilt yet */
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

namespace game::ai {

/* the word at byte offset byteOffset + 2 * layer of a cell record (the layer words of the 0x2A-byte cell records) */
static uint16_t &CellLayerWord(game::map::MapSector *cell, int layer, int byteOffset)
{
    return *reinterpret_cast<uint16_t *>(reinterpret_cast<uint8_t *>(cell) + byteOffset + 2 * layer);
}

/* 0x50E9A0 (cdecl, four arguments, ret 0): the event 2 move of the cell weights. x and y give the position (16 units a cell);
 * from and to are a layer (value >> 4) and an amount (value & 0xF) each. The own cell moves the amount from the word of the
 * layer of from to the word of the layer of to, when its word has the amount; then each cell of the 3 x 3 block around it
 * (rows y - 1, y, y + 1; columns x - 1 to x + 1, the own cell again; a column at or above the limit at 0x805E3C is skipped, the
 * rows are not checked) does the same move on its +0x10 words, and a row stops at the first cell without the amount. The
 * fallback 0x50E900 (cell x, cell y) is called when the own cell is short or any neighbour was. */
void CAIMain::TransferCellWeight(int x, int y, int from, int to)
{
    const uint32_t cellX = static_cast<uint32_t>(x >> 4);
    const uint32_t cellY = static_cast<uint32_t>(y >> 4);
    const int fromLayer = from >> 4;
    const uint32_t fromAmount = static_cast<uint32_t>(from & 0xF);
    const int toLayer = to >> 4;
    const uint32_t toAmount = static_cast<uint32_t>(to & 0xF);
    const uint32_t limit = GAME_VAR(uint32_t, 0x00805E3C);

    game::map::MapSector *own = game::map::MapSector::At(cellX, cellY);
    if (CellLayerWord(own, fromLayer, 0) < fromAmount) {
        UpdateCellNeighbourhood(static_cast<int>(cellX), static_cast<int>(cellY));
        return;
    }
    CellLayerWord(own, fromLayer, 0) = static_cast<uint16_t>(CellLayerWord(own, fromLayer, 0) - fromAmount);
    CellLayerWord(own, toLayer, 0) = static_cast<uint16_t>(CellLayerWord(own, toLayer, 0) + toAmount);

    bool allEnough = true;
    for (int dy = -1; dy <= 1; ++dy) {
        for (int dx = -1; dx <= 1; ++dx) {
            const uint32_t column = cellX + static_cast<uint32_t>(dx);
            if (column >= limit)
                continue;
            game::map::MapSector *cell = game::map::MapSector::At(column, cellY + static_cast<uint32_t>(dy));
            if (CellLayerWord(cell, fromLayer, 0x10) < fromAmount) {
                allEnough = false;
                break;
            }
            CellLayerWord(cell, fromLayer, 0x10) = static_cast<uint16_t>(CellLayerWord(cell, fromLayer, 0x10) - fromAmount);
            CellLayerWord(cell, toLayer, 0x10) = static_cast<uint16_t>(CellLayerWord(cell, toLayer, 0x10) + toAmount);
        }
    }
    if (!allEnough)
        UpdateCellNeighbourhood(static_cast<int>(cellX), static_cast<int>(cellY));
}

/* 0x50E900 (cdecl, two arguments, ret 0): the update of the cell (x, y) and of its 3 x 3 block, the fallback of TransferCellWeight.
 * The centre cell goes through 0x50E390 (once); then the column x with the rows y - 1, y, y + 1, the column x - 1 when x > 0, and the
 * column x + 1 when x < 63. The columns are clipped to the 64-wide grid, the rows are not. 0x50E390 and 0x50E430 stay original: their
 * role is not known yet. Static: it does not use this. */
void CAIMain::UpdateCellNeighbourhood(int cellX, int cellY)
{
    const int lastColumn = 0x3F;   /* the last column of the 64-wide grid of the cells (the original compares with 0x3F) */

    FUN_0050E390_Cell(cellX, cellY);
    FUN_0050E430_Cell(cellX, cellY - 1);
    FUN_0050E430_Cell(cellX, cellY);
    FUN_0050E430_Cell(cellX, cellY + 1);
    if (cellX > 0) {
        FUN_0050E430_Cell(cellX - 1, cellY - 1);
        FUN_0050E430_Cell(cellX - 1, cellY);
        FUN_0050E430_Cell(cellX - 1, cellY + 1);
    }
    if (cellX < lastColumn) {
        FUN_0050E430_Cell(cellX + 1, cellY - 1);
        FUN_0050E430_Cell(cellX + 1, cellY);
        FUN_0050E430_Cell(cellX + 1, cellY + 1);
    }
}

void CAIMain::Event(int type, game::map::MapPosition a, int b, int c)
{
    if (util::STraceEntry *e = util::CTraceRing::Instance().Next()) {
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
        TransferCellWeight(a.X(), a.Y(), b, c);
        return;
    case 3: case 19:
        FUN_00515490_Event(b);
        AIEventBroadcast(this, type, a, b, c);
        return;
    case 4: case 5: case 6: case 17: case 18: case 22: case 23: case 24:
        FUN_00515490_Event(b);
        if (a == 9)
            AIEventBroadcast(this, type, a, b, c);
        else
            AIEventToPlayer(this, type, a, b, c);
        return;
    case 7: case 8: case 9: case 10: case 11: case 13: case 14: case 15: case 16:
    case 20: case 21: case 25: case 26: case 27: case 28:
        if (a == 9)
            AIEventBroadcast(this, type, a, b, c);
        else
            AIEventToPlayer(this, type, a, b, c);
        return;
    case 29:
        FUN_0050EAC0_Event(a, b, c != 0);
        AIEventBroadcast(this, type, a, b, c);
        return;
    default:
        AIEventBroadcast(this, type, a, b, c);
        return;
    }
}

} /* namespace game::ai */

/* 0x50AE30: thunk to CAIMain::Construct */
CAIMain * CC_THISCALL S4R_CAIMain_Ctor(CAIMain *self)
{
    return self->Construct();
}

/* 0x50ADE0: thunk to CAIMain::DtorBody */
void CC_THISCALL S4R_CAIMain_DtorBody(CAIMain *self)
{
    self->DtorBody();
}

/* 0x50AED0: thunk to CAIMain::Start */
void CC_THISCALL S4R_CAIMain_Start(CAIMain *self)
{
    self->Start();
}

/* 0x5085C0: thunk to CAIMain::StopPartGlobals (cdecl, ret 0) */
void CC_CDECL S4R_CAIMain_StopPartGlobals_5085C0(void)
{
    game::ai::CAIMain::StopPartGlobals();
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0 here (no tail jump) */
}

/* 0x508590: thunk to CAIMain::StartPartGlobals (cdecl, ret 0) */
void CC_CDECL S4R_CAIMain_StartPartGlobals_508590(void)
{
    game::ai::CAIMain::StartPartGlobals();
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0 here (no tail jump) */
}

/* 0x5085E0: thunk to CAIMain::SetTickValue (cdecl, ret 0) */
void CC_CDECL S4R_CAIMain_SetTickValue_5085E0(void)
{
    game::ai::CAIMain::SetTickValue();
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0 here (no tail jump) */
}

/* 0x50AF40: thunk to CAIMain::Stop */
void CC_THISCALL S4R_CAIMain_Stop(CAIMain *self)
{
    self->Stop();
}

/* 0x50AF30: thunk to CAIMain::IsActive */
bool CC_THISCALL S4R_CAIMain_IsActive(CAIMain *self)
{
    return self->IsActive();
}

/* 0x50AF80: thunk to CAIMain::CreatePlayer */
void CC_THISCALL S4R_CAIMain_CreatePlayer(CAIMain *self, int player, io::stream::CMemStream *arg)
{
    self->CreatePlayer(player, arg);
}

/* 0x50AFC0: thunk to CAIMain::Update */
void CC_THISCALL S4R_CAIMain_Update(CAIMain *self)
{
    self->Update();
}

/* 0x50B020: thunk to CAIMain::PlayerAdded */
void CC_THISCALL S4R_CAIMain_PlayerAdded(CAIMain *self, int player)
{
    self->PlayerAdded(player);
}

/* 0x50B050: thunk to CAIMain::PlayerRemoved */
void CC_THISCALL S4R_CAIMain_PlayerRemoved(CAIMain *self, int player)
{
    self->PlayerRemoved(player);
}

/* 0x50B0A0: thunk to CAIMain::RemoveAllPlayers */
void CC_THISCALL S4R_CAIMain_RemoveAllPlayers(CAIMain *self)
{
    self->RemoveAllPlayers();
}

/* 0x50B0C0: thunk to CAIMain::HasPlayer */
bool CC_THISCALL S4R_CAIMain_HasPlayer(CAIMain *self, int player)
{
    return self->HasPlayer(player);
}

/* 0x50B0F0: thunk to CAIMain::Event */
void CC_THISCALL S4R_CAIMain_Event(CAIMain *self, int type, int a, int b, int c)
{
    self->Event(type, a, b, c);
}

/* 0x5096A0 */
void CC_CDECL S4R_CAIMain_AddToPlayerCounter(uint32_t player, uint32_t value)
{
    CAIMain::AddToPlayerCounter(player, value);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0 here (no tail jump to the static body) */
}

/* 0x5096A0 (cdecl, two arguments; ret 0): the original 0x4B7760 does the add (see the header) */
void CAIMain::AddToPlayerCounter(uint32_t player, uint32_t value)
{
    reinterpret_cast<void (CC_CDECL *)(uint32_t, uint32_t)>(0x004B7760)(player, value);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0 here (no tail jump to 0x4B7760) */
}

/* 0x5096C0 (cdecl, two arguments; ret 0): the original 0x4B77A0 does the subtraction (see the header) */
void CAIMain::SubtractFromPlayerCounter(uint32_t player, uint32_t value)
{
    reinterpret_cast<void (CC_CDECL *)(uint32_t, uint32_t)>(0x004B77A0)(player, value);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0 here (no tail jump to 0x4B77A0) */
}

/* 0x5096C0 */
void CC_CDECL S4R_CAIMain_SubtractFromPlayerCounter(uint32_t player, uint32_t value)
{
    CAIMain::SubtractFromPlayerCounter(player, value);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0 here (no tail jump to the static body) */
}

/* 0x508EE0 (cdecl, two arguments: the player, the kind; ret 0): the table at 0x72CDD8 has one dword for each player and kind,
   67 kinds a player (the table's owner is not named). */
#define AI_PLAYER_KIND_COUNT_STRIDE 67
uint32_t CAIMain::PlayerKindCount(uint32_t player, uint32_t kind)
{
    return reinterpret_cast<const uint32_t *>(0x0072CDD8)[kind + AI_PLAYER_KIND_COUNT_STRIDE * player];
}

/* 0x508EE0 */
uint32_t CC_CDECL S4R_CAIMain_PlayerKindCount(uint32_t player, uint32_t kind)
{
    const uint32_t result = CAIMain::PlayerKindCount(player, kind);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0 here (no tail jump to the static body) */
    return result;
}

void CAIMain::UpdateAroundPosition(int x, int y)
{
    UpdateCellNeighbourhood(x >> 4, y >> 4);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0 (no tail jump to the static body) */
}

void CC_CDECL S4R_CAIMain_UpdateCellNeighbourhood(int cellX, int cellY)
{
    CAIMain::UpdateCellNeighbourhood(cellX, cellY);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0 here (no tail jump to the static body) */
}

void CC_CDECL S4R_CAIMain_UpdateAroundPosition(int x, int y)
{
    CAIMain::UpdateAroundPosition(x, y);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0 here (no tail jump to the static body) */
}

void CC_CDECL S4R_CAIMain_TransferCellWeight(int x, int y, int from, int to)
{
    CAIMain::TransferCellWeight(x, y, from, to);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0 here (no tail jump to the static body) */
}

/* 0x50B3C0 (slot 12): the record P of the player (a dword at 0x805F50 + player * 0x17C, AI_PLAYER_RECORD_TABLE); its word 11
 * (+0x2C) and the player go to 0x5096A0 (cdecl, two arguments: player, value). The field is not named yet. */
void CAIMain::ForwardPlayerRecordField(int player)
{
    const uint32_t index = static_cast<uint32_t>(player);
    const uint32_t *record = reinterpret_cast<const uint32_t *>(
        *reinterpret_cast<const uint32_t *>(AI_PLAYER_RECORD_TABLE + index * AI_PLAYER_RECORD_STRIDE));
    const uint32_t value = record[11];
    AddToPlayerCounter(index, value);
}

/* 0x50B3F0 (slot 13): the kind code (kind - 0x1D, at most 0x19) selects one of five static objects through the byte table
 * 0,5,5,1,5,...,2,3,4 and the jump table (0x50B438): code 0 gives 0x7D8FA8, 1 gives 0x7D8F98, 2 gives 0x7D8968, 3 gives 0x7D8FC8,
 * 4 gives 0x7D8FB8; code 5 and every kind outside the table give null. */
void *CAIMain::GlobalForKind(int kind)
{
    static const uint8_t kCodeOfKind[26] = {0, 5, 5, 1, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 2, 3, 4};
    static const uintptr_t kObjects[5] = {0x007D8FA8, 0x007D8F98, 0x007D8968, 0x007D8FC8, 0x007D8FB8};
    const uint32_t index = static_cast<uint32_t>(kind) - 0x1D;
    if (index > 0x19)
        return nullptr;
    const uint8_t code = kCodeOfKind[index];
    return code < 5 ? reinterpret_cast<void *>(kObjects[code]) : nullptr;
}

/* 0x50B470 (slot 14): ret 4, no body. */
void CAIMain::NoOpSlot14(int arg)
{
    (void)arg;
}

void CC_THISCALL S4R_CAIMain_ForwardPlayerRecordField(CAIMain *self, int player)
{
    (void)self;
    CAIMain::ForwardPlayerRecordField(player);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
}

void *CC_THISCALL S4R_CAIMain_GlobalForKind(CAIMain *self, int kind)
{
    (void)self;
    void *r = CAIMain::GlobalForKind(kind);
    __asm__ __volatile__("" ::: "memory");
    return r;
}

void CC_THISCALL S4R_CAIMain_NoOpSlot14(CAIMain *self, int arg)
{
    (void)self;
    CAIMain::NoOpSlot14(arg);
    __asm__ __volatile__("" ::: "memory");
}
