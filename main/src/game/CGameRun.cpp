/**
 * @file CGameRun.cpp
 * @brief CGameRun
 * @details
 *   one game tick: CGameRun::Run (0x4E5030)
 *   Statistics: `S4R_PlayerStat_Update` (0x4B9CE0): the per-player statistic, the value from the record's tables, the AI object's flag at
 *   0x65F01C and the buildings' counts at 0x6E4F80 through 0x4261D0, clamped and scaled. The two coded values per player,
 *   `S4R_StatValueA` (0x4B72F0) and `S4R_StatValueB` (0x4B74D0), are XOR-coded words at 0x7D1B6C / 0x7D1B70. Seed traces of Romans 1,
 *   Vikings 1 and Mayans 1 with and without them: identical.
 */

/*
 * CGameRun.cpp - one game tick: CGameRun::Run (0x4E5030)
 *
 * Called by CStateGame::Run (CStateGame_Run.cpp) for every tick the game session releases. It updates the
 * subsystems in a fixed order; every step first writes an entry to the game's trace ring (the names
 * below are the trace texts of the original). Rebuilt here as well: the camera that follows an object
 * (0x4E4BD0), the play time reminder (0x4CAF90), the player colours of
 * the minimap step (0x4F0BC0) and the statistics step (CStatistic::Update 0x4BA120 and its three
 * loops). The logic is in CLogic.cpp, the sound in CSoundManager.cpp; AI, tiling, script and animals are
 * still original; the eco sectors are in CEcoSectorManager.cpp.
 */
#include "game/map/MapVisibility.hpp"
#include "s4.h"
#include "game/map/CTiling.hpp"
#include "game/map/CFogging.hpp"
#include "game/map/Landscape.hpp"
#include "util/SoldierWatch.hpp"
#include "engine/IGfxEngine.hpp"
#include "resources/CSoundManager.hpp"
#include "game/script/CGameScriptManager.hpp"
#include "game/ecosector/CEcoSectorManager.hpp"
#include "game/ai/CAIMain.hpp"
using game::script::CGameScriptManager;
using game::ecosector::CEcoSectorManager;
#include "util/CTraceRing.hpp"
#include "game/simulation/CLogic.hpp"
#include "game/CGameType.hpp"
#include "game/CGameClock.hpp"
#include "game/statistics/CStatistic.hpp"
#include "game/CTextMsgHandler.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/animals/CAnimalManager.hpp"
#include "CWorldManager.hpp"
using util::STraceEntry;
using game::simulation::CLogic;
using game::CTextMsgHandler;
using game::CGameType;
using game::statistics::CStatistic;
using game::simulation::ObjectBase;
#include "util/Ftol.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/objects/MovingEntity.hpp"
#include "game/CPlayerManager.hpp"
#include "game/CCameraFollow.hpp"
#include "game/CPlayTimeReminder.hpp"
#include "game/CPlayerViewColors.hpp"
#include "game/roles/GoalTable.hpp"
#include "game/states/CStateGame.hpp"
#include "game/simulation/CMapObjectMgr.hpp"

using game::simulation::ObjectFlags;

using game::map::Heading;

using game::simulation::CObjectList;

/* g_pGameType (0xA326C0): +0 current tick, +0x2c random seed, +0x30 random counter */

static void Trace(const char *format)
{
    unsigned counter = CGameType::Current()->random.counter, seed = CGameType::Current()->random.seed;
    if (STraceEntry *e = util::CTraceRing::Instance().Next()) {
        e->format = format;
        e->a      = seed;
        e->b      = counter;
    }
}





/* ------------------------------------------------------------------------ */
/* 0x4E4BD0: the camera, once per tick                                       */
/* ------------------------------------------------------------------------ */

/* The view follows an object (id at 0xA18262, its +4 at 0xA18264) while it is valid and on a visible
   cell, moving with it from cell to cell; otherwise it stays on the cell at 0xA1826C / 0xA18270.
   A cell (x, y) is at view position X = (x - y/2) * W - 87 - W/24 * 40, Y = y * W/2 - W/24 * 10 - 95
   (W = 0x66177C) minus the render height of the cell. The x87 code is written out as the original's,
   instruction by instruction (fsubp st(1) / st(2) as bytes, since assemblers disagree on their AT&T
   names), so that the rounding is the same. */
#define RTDynamicCast ((void *(CC_CDECL *)(void *, long, const void *, const void *, int))0x005B03B0)
#define TD_IEntity       ((const void *)0x00626AD8)
#define TD_IMovingEntity ((const void *)0x00626D00)

#define X87_FSUBP_ST1 ".byte 0xDE, 0xE9\n\t" /* fsubp st(1), st: st(1) = st(1) - st(0), pop */
#define X87_FSUBP_ST2 ".byte 0xDE, 0xEA\n\t" /* fsubp st(2), st */
#define X87_CLOBBERS  "eax", "ecx", "edx", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)", "memory"

/* the view position of a cell without height (0x4E4F9F, 0x4E4F2B, 0x4E4E90) */
static void CellToView(const int *x, const int *y, int *vx, int *vy)
{
    __asm__ volatile("fildl  0x0066177C\n\t"
                     "fildl  %[y]\n\t"
                     "fld    %%st(1)\n\t"
                     "fmull  0x005DC460\n\t"
                     "fld    %%st(2)\n\t"
                     "fmull  0x005C5D18\n\t"
                     "fmul   %%st(2), %%st\n\t"
                     "fld    %%st(1)\n\t"
                     "fmull  0x005DC458\n\t" X87_FSUBP_ST1
                     "fsubl  0x005DC450\n\t"
                     "calll  *%[ftol]\n\t"
                     "movl   %%eax, %[vy]\n\t"
                     "fildl  %[x]\n\t"
                     "fxch   %%st(2)\n\t"
                     "fmull  0x005C5D18\n\t" X87_FSUBP_ST2
                     "fxch   %%st(1)\n\t"
                     "fmul   %%st(2), %%st\n\t"
                     "fsubl  0x005DC440\n\t"
                     "fxch   %%st(1)\n\t"
                     "fmull  0x005DC448\n\t" X87_FSUBP_ST1
                     "calll  *%[ftol]\n\t"
                     "movl   %%eax, %[vx]\n\t"
                     "fstp   %%st(0)\n\t"
                     : [vx] "=m"(*vx), [vy] "=m"(*vy)
                     : [x] "m"(*x), [y] "m"(*y), [ftol] "m"(kFtol)
                     : X87_CLOBBERS);
}

/* the followed object's cell minus its render height h (0x4E4CC2) */
static void ObjectCellToView(const int *x, const int *y, const int *h, int *vx, int *vy)
{
    __asm__ volatile("fildl  0x0066177C\n\t"
                     "fildl  %[y]\n\t"
                     "fld    %%st(1)\n\t"
                     "fmull  0x005DC460\n\t"
                     "fld    %%st(2)\n\t"
                     "fmull  0x005C5D18\n\t"
                     "fmul   %%st(2), %%st\n\t"
                     "fld    %%st(1)\n\t"
                     "fmull  0x005DC458\n\t" X87_FSUBP_ST1
                     "fisubl %[h]\n\t"
                     "fsubl  0x005DC450\n\t"
                     "calll  *%[ftol]\n\t"
                     "movl   %%eax, %[vy]\n\t"
                     "fildl  %[x]\n\t"
                     "fxch   %%st(2)\n\t"
                     "fmull  0x005C5D18\n\t" X87_FSUBP_ST2
                     "fxch   %%st(1)\n\t"
                     "fmul   %%st(2), %%st\n\t"
                     "fxch   %%st(1)\n\t"
                     "fmull  0x005DC448\n\t" X87_FSUBP_ST1
                     "fsubl  0x005DC440\n\t"
                     "calll  *%[ftol]\n\t"
                     "movl   %%eax, %[vx]\n\t"
                     "fstp   %%st(0)\n\t"
                     : [vx] "=m"(*vx), [vy] "=m"(*vy)
                     : [x] "m"(*x), [y] "m"(*y), [h] "m"(*h), [ftol] "m"(kFtol)
                     : X87_CLOBBERS);
}

/* the cell the object moves to, minus its render height h (0x4E4DA7); the terms in another order */
static void TargetCellToView(const int *x, const int *y, const int *h, int *vx, int *vy)
{
    __asm__ volatile("fildl  %[y]\n\t"
                     "fildl  0x0066177C\n\t"
                     "fld    %%st(0)\n\t"
                     "fmull  0x005DC460\n\t"
                     "fildl  %[x]\n\t"
                     "fld    %%st(3)\n\t"
                     "fmull  0x005C5D18\n\t" X87_FSUBP_ST1
                     "fmul   %%st(2), %%st\n\t"
                     "fsubl  0x005DC440\n\t"
                     "fld    %%st(1)\n\t"
                     "fmull  0x005DC448\n\t" X87_FSUBP_ST1
                     "calll  *%[ftol]\n\t"
                     "movl   %%eax, %[vx]\n\t"
                     "fxch   %%st(1)\n\t"
                     "fmull  0x005C5D18\n\t"
                     "fmul   %%st(2), %%st\n\t"
                     "fxch   %%st(1)\n\t"
                     "fmull  0x005DC458\n\t" X87_FSUBP_ST1
                     "fsubl  0x005DC450\n\t"
                     "fisubl %[h]\n\t"
                     "calll  *%[ftol]\n\t"
                     "movl   %%eax, %[vy]\n\t"
                     "fstp   %%st(0)\n\t"
                     : [vx] "=m"(*vx), [vy] "=m"(*vy)
                     : [x] "m"(*x), [y] "m"(*y), [h] "m"(*h), [ftol] "m"(kFtol)
                     : X87_CLOBBERS);
}

/* (int)(d * (1/255.0) * progress) for both distances (0x4E4E14) */
static void StepTowards(const int *progress, const int *dx, const int *dy, int *sx, int *sy)
{
    __asm__ volatile("fildl  %[p]\n\t"
                     "fildl  %[dx]\n\t"
                     "fmull  0x005DC438\n\t"
                     "fmul   %%st(1), %%st\n\t"
                     "calll  *%[ftol]\n\t"
                     "movl   %%eax, %[sx]\n\t"
                     "fildl  %[dy]\n\t"
                     "fmull  0x005DC438\n\t"
                     "fmul   %%st(1), %%st\n\t"
                     "calll  *%[ftol]\n\t"
                     "movl   %%eax, %[sy]\n\t"
                     "fstp   %%st(0)\n\t"
                     : [sx] "=m"(*sx), [sy] "=m"(*sy)
                     : [p] "m"(*progress), [dx] "m"(*dx), [dy] "m"(*dy), [ftol] "m"(kFtol)
                     : X87_CLOBBERS);
}

static int RenderHeightAt(int x, int y)
{
    /* a dword per cell, low byte = height */
    return engine::IGfxEngine::Current()->GetRenderHeight((uint8_t)game::map::Landscape::Get().Dwords()[y * game::map::Landscape::Get().Size() + x]);
}

static void ViewOnStoredCell()
{
    int vx, vy;
    CellToView(&game::CCameraFollow::ViewCellX(), &game::CCameraFollow::ViewCellY(), &vx, &vy);
    engine::IGfxEngine::Current()->SetCameraViewPosition(vx, vy);
}

void CC_CDECL S4R_UpdateCamera()
{
    ObjectBase *obj = CObjectList::Instance()[game::CCameraFollow::FollowId()];
    int   tag = obj ? obj->serial : 0;
    if (tag != game::CCameraFollow::FollowTag() || !obj || !obj->serial) {
        ViewOnStoredCell();
        return;
    }
    game::map::MapPosition pos = obj->pos; /* x in the low word, y in the high word */
    if ((unsigned)obj->HasFlag(ObjectFlags::Held) || !pos) {
        ViewOnStoredCell();
        return;
    }
    game::simulation::MovingEntity *moving =
        static_cast<game::simulation::MovingEntity *>(RTDynamicCast(obj, 0, TD_IEntity, TD_IMovingEntity, 0));
    int   h      = RenderHeightAt(pos.X(), pos.Y());
    game::CCameraFollow::ViewCellX() = obj->pos.X();
    game::CCameraFollow::ViewCellY() = obj->pos.Y();
    pos          = obj->pos;
    if (!((bool (CC_THISCALL *)(void *, int, int))VFUNC(::game::map::MapVisibilityObject(), 8))(::game::map::MapVisibilityObject(), pos.X(), pos.Y())) {
        /* the cell is not visible: stop following */
        game::CCameraFollow::ViewCellX() = obj->pos.X();
        game::CCameraFollow::ViewCellY() = obj->pos.Y();
        game::CCameraFollow::FollowId()  = 0;
        game::CCameraFollow::FollowTag() = 0;
        ViewOnStoredCell();
        return;
    }
    int vx = 0, vy = 0;
    /* quirk of the original kept: an object that is no IMovingEntity puts the view at (0, 0) */
    if (moving) {
        pos   = obj->pos;
        int x = pos.X(), y = pos.Y();
        ObjectCellToView(&x, &y, &h, &vx, &vy);
        int progress = moving->stepRemaining; /* of the step to the next cell, 0-255 */
        if (progress) {
            switch (moving->heading) { /* the cell the step started from: one step against the heading */
            case game::map::Heading::East:        x--; break;
            case game::map::Heading::SouthEast:   x--; y--; break;
            case game::map::Heading::SouthWest:        y--; break;
            case game::map::Heading::West:       x++; break;
            case game::map::Heading::NorthWest: x++; y++; break;
            case game::map::Heading::NorthEast:       y++; break;
            }
            int h2 = RenderHeightAt(x, y);
            int tx, ty;
            TargetCellToView(&x, &y, &h2, &tx, &ty);
            int dx = vx - tx, dy = vy - ty;
            dx = dx < 0 ? -dx : dx;
            dy = dy < 0 ? -dy : dy;
            int sx, sy;
            StepTowards(&progress, &dx, &dy, &sx, &sy);
            vx = vx > tx ? vx - sx : vx + sx;
            vy = vy > ty ? vy - sy : vy + sy;
        }
    }
    engine::IGfxEngine::Current()->SetCameraViewPosition(vx, vy);
}

/* ------------------------------------------------------------------------ */
/* 0x4CAF90: a reminder message every 1800 s of game time                    */
/* ------------------------------------------------------------------------ */

bool CC_CDECL S4R_CheckPlayTimeReminder()
{
    long long tick = static_cast<unsigned>(game::CGameClock::Instance().GetTick());
    unsigned  sec;
    __asm__ volatile("fildll %[t]\n\t"
                     "fmuls  0x005D6548\n\t" /* 0.071f: seconds per tick */
                     "calll  *%[ftol]\n\t"
                     : "=a"(sec)
                     : [t] "m"(tick), [ftol] "m"(kFtol)
                     : "edx", "ecx", "st", "memory");
    if (game::CPlayTimeReminder::LastReminder() + 1800 < sec) {
        game::CPlayTimeReminder::LastReminder() = sec;
        CTextMsgHandler::ShowPlayerMessage(0x1BD, ::game::CPlayerManager::LocalPlayer());
    }
    return true;
}

/* ------------------------------------------------------------------------ */
/* 0x4F0BC0: the player colours as seen by the local player                  */
/* ------------------------------------------------------------------------ */

/* three dwords per player from 0x7D1410 (player 1): own (0x7D1470), allied (0x7D147C) or enemy
   (0x7D1488) colours; players are allied when their team (0x8076DC + 4 * player) is the same */

void CC_CDECL S4R_UpdatePlayerColors()
{
    int team = game::CPlayerManager::Team(::game::CPlayerManager::LocalPlayer());
    int n    = game::CPlayerManager::NumPlayers();
    if (n < 1)
        return;
    int enemy2 = game::CPlayerViewColors::Enemy()[2]; /* read once, before the loop */
    for (int p = 1; p <= n; p++) {
        int *c = game::CPlayerViewColors::Of(p);
        if (p == ::game::CPlayerManager::LocalPlayer()) {
            c[0] = game::CPlayerViewColors::Own()[0], c[1] = game::CPlayerViewColors::Own()[1], c[2] = game::CPlayerViewColors::Own()[2];
        } else if (game::CPlayerManager::Team(p) == team) {
            c[0] = game::CPlayerViewColors::Ally()[0], c[1] = game::CPlayerViewColors::Ally()[1], c[2] = game::CPlayerViewColors::Ally()[2];
        } else {
            c[0] = game::CPlayerViewColors::Enemy()[0], c[1] = game::CPlayerViewColors::Enemy()[1], c[2] = enemy2;
        }
    }
}

/* test switch (not part of the original): S4REBUILD_TRACESEED=N logs the random state and checksums
   of two map layers every N ticks, to compare runs of the rebuilt and the original code */
static void TraceSeed()
{
    static int every = -1;
    if (every < 0) {
        char v[16] = "";
        every = GetEnvironmentVariableA("S4REBUILD_TRACESEED", v, sizeof v) ? atoi(v) : 0;
    }
    unsigned tick = static_cast<unsigned>(CGameType::Current()->tick);
    if (every <= 0 || tick % (unsigned)every != 0)
        return;
    unsigned size = (unsigned)game::map::Landscape::Get().Size(), cells = size * size;
    const uint8_t  *level = game::map::Landscape::Get().LevelBytes();
    const uint16_t *word  = ::game::map::Landscape::Get().ObjectStore();
    unsigned        sumLevel = 0, sumWord = 0;
    for (unsigned i = 0; i < cells; i++) {
        sumLevel = sumLevel * 31 + level[i];
        sumWord  = sumWord * 31 + word[i];
    }
    /* the statistics object (0x9A70 bytes) and the player colours */
    unsigned       sumStat = 0;
    const uint8_t *stat    = (const uint8_t *)&CStatistic::Instance();
    for (unsigned i = 0; i < 0x9A70; i++)
        sumStat = sumStat * 31 + stat[i];
    for (unsigned i = 0; i < 8 * 3; i++)
        sumStat = sumStat * 31 + ((const unsigned *)0x007D1410)[i];
    S4R_Log("tick %u: seed %08X counter %u levels %08X words %08X stat %08X", tick, CGameType::Current()->random.seed, CGameType::Current()->random.counter, sumLevel,
            sumWord, sumStat);
}

bool CC_CDECL S4R_GameRun_Run()
{
    {
        unsigned counter = CGameType::Current()->random.counter, tick = static_cast<unsigned>(CGameType::Current()->tick), seed = CGameType::Current()->random.seed;
        if (STraceEntry *e = util::CTraceRing::Instance().Next()) {
            e->format = (const char *)0x00654C14; /* "==> GameRun::Run(): tick %u, seed 0x%08x, counter %u" */
            e->a      = tick;
            e->b      = seed;
            e->c      = counter;
        }
    }
    /* the rebuilt steps below are called through their original addresses, so S4REBUILD_SKIP can
       switch between the rebuilt and the original code */
    S4R_UpdateCamera(); /* 0x4E4BD0 */
    S4R_CheckPlayTimeReminder(); /* 0x4CAF90 */
    Trace((const char *)0x00654BE4); /* "--> Logic::Update()" */
    S4R_CLogic_Update(CLogic::Current()); /* 0x4B2860 */
    Trace((const char *)0x00654BB8); /* "--> AI::Update()" */
    game::ai::CAIMain::Current()->Update(); /* 0x50AFC0, the AI manager's slot 6 */
    Trace((const char *)0x00654B88); /* "--> Tiling::Update()" */
    game::map::CTiling::Current()->Update();
    Trace((const char *)0x00654B58); /* "--> Script::Update()" */
    CGameScriptManager::OfGameRun()->Update(static_cast<unsigned>(CGameType::Current()->tick));
    Trace((const char *)0x00654B28); /* "--> Animal::Update()" */
    game::animals::CAnimalManager::Instance().Update(); /* 0x415E80 */
    Trace((const char *)0x00654AF8); /* "--> Sound::Update()" */
    resources::CSoundManager::Current()->Update(); /* CSoundManager.cpp */
    Trace((const char *)0x00654AC4); /* "--> EcoSector::Update()" */
    game::ecosector::CEcoSectorManager::Instance().Update();
    Trace((const char *)0x00654A94); /* "--> Minimap::Update()" */
    S4R_UpdatePlayerColors(); /* 0x4F0BC0 */
    Trace((const char *)0x00654A60); /* "--> Statistic::Update()" */
    S4R_Statistic_Update((char *)&CStatistic::Instance());
    Trace((const char *)0x00654A2C); /* "--> End of CGameRun::Run()" */
    TraceSeed();
    util::SoldierWatchTick(); /* TEST ONLY: debug watch, active only with S4REBUILD_WATCH=1 */
    return true;
}

/* 0x4E5270 (cdecl, no arguments; ret 0; ecx is not read): the exit of the game run, called once by the CStateGame body
 * (0x4C5340, CStateGame_Dtor.cpp). Named after its trace text "==> CGameRun::Exit()...". At the ret, al is 1 (bool true);
 * the only caller does not read it. The listing, in order:
 *   1. the sync ring at 0x65D588 gets the exit line when its index is not negative (CTraceRing::Next returns null then);
 *   2. both sync rings (0x65D588, 0x65D58C) are stopped;
 *   3. the object at 0x66063C (CFogging) gets virtual slot 3, no arguments;
 *   4. the graphics engine's SetObjectLayerAccess with three null arguments (its IAT entry);
 *   5. the AI manager (0x65F01C) gets virtual slot 5, no arguments;
 *   6. the object at 0x7792A0 gets virtual slot 2 with flag 1, then the pointer is cleared;
 *   7. the object at 0xA32A24 is destroyed by 0x474150 (thiscall) and operator delete, then cleared;
 *   8. the object at 0xA32A2C is destroyed by 0x4754A0 (thiscall) and operator delete, then cleared;
 *   9. the animal manager is cleared (CAnimalManager::Clear, 0x4157E0);
 *  10. the object at 0xA32A28 gets virtual slot 0 with flag 1, then the pointer is cleared;
 *  11. the object at +0xB0 of the CStateGame at 0xA32A04 gets virtual slot 0 with flag 1, then the field is cleared. The
 *      CStateGame pointer is read again after the call, as the listing does (the field name is not known yet);
 *  12. the player flags are reset (CPlayerManager::ResetFlags, 0x4F1420);
 *  13. the tiling object (0x5F916C) gets virtual slot 1, no arguments;
 *  14. the world's global buffers are released (CWorldManager::ReleaseGlobals, 0x4018E0);
 *  15. the byte at 0x7B8B64 is set to 0.
 * The original has no EH frame here. */
bool CC_CDECL S4R_GameRun_Exit()
{
    if (STraceEntry *e = util::CTraceRing::Instance().Next())
        e->format = (const char *)0x00654C4C; /* "==> CGameRun::Exit()..." */
    util::CTraceRing::Instance().Stop();
    util::CTraceRing::Evaluation().Stop();

    {
        void *fogging = game::map::CFogging::Current();
        void **vtable = *reinterpret_cast<void ***>(fogging);
        ((void (CC_THISCALL *)(void *))vtable[3])(fogging);
    }
    ::engine::IGfxEngine::Current()->SetObjectLayerAccess(nullptr, nullptr, nullptr);
    {
        void *ai = game::ai::CAIMain::Current();
        void **vtable = *reinterpret_cast<void ***>(ai);
        ((void (CC_THISCALL *)(void *))vtable[5])(ai);
    }
    if (void *script = game::script::CGameScriptManager::OfGameRun()) {
        void **vtable = *reinterpret_cast<void ***>(script);
        ((void (CC_THISCALL *)(void *, int))vtable[2])(script, 1);
        game::script::CGameScriptManager::OfGameRun() = nullptr;
    }
    if (void *a = game::roles::GoalTable::Current()) {
        static_cast<game::roles::GoalTable *>(a)->Destruct();
        game_delete(a);
        GAME_VAR(void *, 0x00A32A24) = nullptr;
    }
    if (void *b = GAME_VAR(void *, 0x00A32A2C)) {
        static_cast<game::simulation::CMapObjectMgr *>(b)->Destruct();
        game_delete(b);
        GAME_VAR(void *, 0x00A32A2C) = nullptr;
    }
    game::animals::CAnimalManager::Instance().Clear();
    if (void *c = game::simulation::CLogic::Current()) {
        void **vtable = *reinterpret_cast<void ***>(c);
        ((void (CC_THISCALL *)(void *, int))vtable[0])(c, 1);
        game::simulation::CLogic::Current() = nullptr;
    }
    if (void *d = *reinterpret_cast<void **>(static_cast<uint8_t *>(static_cast<void *>(game::states::game::CStateGame::Current())) + 0xB0)) {
        void **vtable = *reinterpret_cast<void ***>(d);
        ((void (CC_THISCALL *)(void *, int))vtable[0])(d, 1);
        *reinterpret_cast<void **>(static_cast<uint8_t *>(static_cast<void *>(game::states::game::CStateGame::Current())) + 0xB0) = nullptr;
    }
    game::CPlayerManager::ResetFlags();
    {
        void *tiling = game::map::CTiling::Current();
        void **vtable = *reinterpret_cast<void ***>(tiling);
        ((void (CC_THISCALL *)(void *))vtable[1])(tiling);
    }
    CWorldManager::ReleaseGlobals();
    GAME_VAR(uint8_t, 0x007B8B64) = 0;
    return true;
}

/* 0x476CF0: an empty method of the object at *0xA32A2C (one argument) */
void CC_THISCALL S4R_Stub_00476CF0(void *self, unsigned arg) { (void)self; (void)arg; }
