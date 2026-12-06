/*
 * gamerun.cpp - one game tick: CGameRun::Run (0x4E5030)
 *
 * Called by CStateGame::Run (ingame.cpp) for every tick the game session releases. It updates the
 * subsystems in a fixed order; every step first writes an entry to the game's trace ring (the names
 * below are the trace texts of the original). The subsystems themselves are still original code.
 */
#include "s4.h"

/* trace ring at *0x65D588: int next (negative = off), then 0x800 entries of 0x18 bytes */
struct TraceEntry { const char *format; unsigned a, b, c; unsigned pad[2]; };
struct TraceRing  { int next; unsigned pad; TraceEntry entries[0x800]; };
#define g_pTraceRing   GAME_VAR(TraceRing *, 0x0065D588)

/* 0x41EDD0: the next entry, or NULL when tracing is off */
static TraceEntry *TraceNext()
{
    TraceRing *ring = g_pTraceRing;
    int        i    = ring->next;
    if (i < 0)
        return NULL;
    ring->next = (i + 1) & 0x7FF;
    return &ring->entries[i];
}

/* g_pGameType (0xA326C0): +0 current tick, +0x2c random seed, +0x30 random counter */
#define GT_INT(off) (*(unsigned *)(GAME_VAR(char *, 0x00A326C0) + (off)))

static void Trace(const char *format)
{
    unsigned counter = GT_INT(0x30), seed = GT_INT(0x2C);
    if (TraceEntry *e = TraceNext()) {
        e->format = format;
        e->a      = seed;
        e->b      = counter;
    }
}

#define FUN_004e4bd0                 ((void (CC_CDECL *)(void))0x004E4BD0)
#define FUN_004caf90                 ((void (CC_CDECL *)(void))0x004CAF90)
#define FUN_004b2860_Logic_Update    ((void (CC_THISCALL *)(void *))0x004B2860)
#define FUN_0047dd10_Script_Update   ((void (CC_THISCALL *)(void *, unsigned))0x0047DD10)
#define FUN_00415e80_Animal_Update   ((void (CC_THISCALL *)(void *))0x00415E80)
#define FUN_004f4c60_Sound_Update    ((void (CC_THISCALL *)(void *))0x004F4C60)
#define FUN_0049fee0_EcoSector_Update ((void (CC_THISCALL *)(void *))0x0049FEE0)
#define FUN_004f0bc0_Minimap_Update  ((void (CC_CDECL *)(void))0x004F0BC0)
#define FUN_004ba120_Statistic_Update ((void (CC_THISCALL *)(void *))0x004BA120)

#define g_pLogic      GAME_VAR(void *, 0x00A32A28)
#define g_pAI         GAME_VAR(void *, 0x0065F01C) /* virtual Update = slot 6 */
#define g_pTiling     GAME_VAR(void *, 0x005F916C) /* virtual Update = slot 2 */
#define g_pScript     GAME_VAR(void *, 0x007792A0)
#define g_animals     ((void *)0x0068CDB8)
#define g_ecoSectors  ((void *)0x00779890)
/* g_statistic 0x795938: the object copied by CStateGame::OnGameEnd */

bool CC_CDECL S4R_GameRun_Run()
{
    {
        unsigned counter = GT_INT(0x30), tick = GT_INT(0), seed = GT_INT(0x2C);
        if (TraceEntry *e = TraceNext()) {
            e->format = (const char *)0x00654C14; /* "==> GameRun::Run(): tick %u, seed 0x%08x, counter %u" */
            e->a      = tick;
            e->b      = seed;
            e->c      = counter;
        }
    }
    FUN_004e4bd0();
    FUN_004caf90();
    Trace((const char *)0x00654BE4); /* "--> Logic::Update()" */
    FUN_004b2860_Logic_Update(g_pLogic);
    Trace((const char *)0x00654BB8); /* "--> AI::Update()" */
    ((void (CC_THISCALL *)(void *))VFUNC(g_pAI, 6))(g_pAI);
    Trace((const char *)0x00654B88); /* "--> Tiling::Update()" */
    ((void (CC_THISCALL *)(void *))VFUNC(g_pTiling, 2))(g_pTiling);
    Trace((const char *)0x00654B58); /* "--> Script::Update()" */
    FUN_0047dd10_Script_Update(g_pScript, GT_INT(0));
    Trace((const char *)0x00654B28); /* "--> Animal::Update()" */
    FUN_00415e80_Animal_Update(g_animals);
    Trace((const char *)0x00654AF8); /* "--> Sound::Update()" */
    FUN_004f4c60_Sound_Update(g_pMusic);
    Trace((const char *)0x00654AC4); /* "--> EcoSector::Update()" */
    FUN_0049fee0_EcoSector_Update(g_ecoSectors);
    Trace((const char *)0x00654A94); /* "--> Minimap::Update()" */
    FUN_004f0bc0_Minimap_Update();
    Trace((const char *)0x00654A60); /* "--> Statistic::Update()" */
    FUN_004ba120_Statistic_Update((void *)0x00795938);
    Trace((const char *)0x00654A2C); /* "--> End of CGameRun::Run()" */
    return true;
}
