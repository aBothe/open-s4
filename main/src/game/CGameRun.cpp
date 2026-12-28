/**
 * @file CGameRun.cpp
 * @brief CGameRun
 * @details
 *   one game tick: CGameRun::Run (0x4E5030)
 *   Statistics: `S4R_PlayerStat_Update` (0x4B9CE0): the per-player statistic, the value from the record's tables, the AI object's flag at
 *   0x65F01C and the buildings' counts at 0x6E4F80 through 0x4261D0, clamped and scaled. The two coded values per player,
 *   `S4R_PlayerMana` (0x4B72F0) and `S4R_StatValueB` (0x4B74D0), are XOR-coded words at 0x7D1B6C / 0x7D1B70. Seed traces of Romans 1,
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
#include "engine/ExeImage.hpp"
#include "game/cheats/PlayerManacopters.hpp"
#include "game/map/MapVisibility.hpp"
#include "s4.h"
#include "game/RttiTypes.hpp"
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
#include "game/GameRunFlags.hpp"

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
#define RTDynamicCast msvc6::RTDynamicCast

#define X87_FSUBP_ST1 ".byte 0xDE, 0xE9\n\t" /* fsubp st(1), st: st(1) = st(1) - st(0), pop */
#define X87_FSUBP_ST2 ".byte 0xDE, 0xEA\n\t" /* fsubp st(2), st */
#define X87_CLOBBERS  "eax", "ecx", "edx", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)", "memory"

// Origin (inferred): compiler-generated from ordinary C++ (MSVC-style codegen: 2 _ftol calls for the float->int casts, x87 ops fmul/fild/fld/fsubp)
// Float->int: _ftol truncation (call 0x5B043E, 2x)
// Original listing 0x004E4E90 (43 insns):
//  004E4E90  mov eax, dword ptr [esi + 0x18]
//  004E4E93  fild dword ptr [0x66177c]
//  004E4E99  and eax, 0xffff
//  004E4E9E  mov dword ptr [0xa1826c], eax
//  004E4EA3  mov ecx, dword ptr [esi + 0x18]
//  004E4EA6  sar ecx, 0x10
//  004E4EA9  mov dword ptr [0xa18270], ecx
//  004E4EAF  mov word ptr [0xa18262], bx
//  004E4EB6  fild dword ptr [0xa18270]
//  004E4EBC  fld st(1)
//  004E4EBE  fmul qword ptr [0x5dc460]
//  004E4EC4  fld st(2)
//  004E4EC6  fmul qword ptr [0x5c5d18]
//  004E4ECC  mov dword ptr [0xa18264], ebx
//  004E4ED2  fmul st(2)
//  004E4ED4  fld st(1)
//  004E4ED6  fmul qword ptr [0x5dc458]
//  004E4EDC  fsubp st(1)
//  004E4EDE  fsub qword ptr [0x5dc450]
//  004E4EE4  call 0x5b043e
//  004E4EE9  fild dword ptr [0xa1826c]
//  004E4EEF  fxch st(2)
//  004E4EF1  fmul qword ptr [0x5c5d18]
//  004E4EF7  push eax
//  004E4EF8  fsubp st(2)
//  004E4EFA  fxch st(1)
//  004E4EFC  fmul st(2)
//  004E4EFE  fsub qword ptr [0x5dc440]
//  004E4F04  fxch st(1)
//  004E4F06  fmul qword ptr [0x5dc448]
//  004E4F0C  fsubp st(1)
//  004E4F0E  call 0x5b043e
//  004E4F13  mov edx, dword ptr [0xa32a08]
//  004E4F19  push eax
//  004E4F1A  push edx
//  004E4F1B  fstp st(0)
//  004E4F1D  call dword ptr [0x5c1200]
//  004E4F23  pop edi
//  004E4F24  pop esi
//  004E4F25  pop ebp
//  004E4F26  pop ebx
//  004E4F27  add esp, 0x14
//  004E4F2A  ret
/* the view position of a cell without height (0x4E4F9F, 0x4E4F2B, 0x4E4E90) */
static void CellToView(const int *x, const int *y, int *vx, int *vy)
{
    __asm__ volatile("fildl  _S4R_ExeImage+0x26177C\n\t"
                     "fildl  %[y]\n\t"
                     "fld    %%st(1)\n\t"
                     "fmull  _S4R_ExeImage+0x1DC460\n\t"
                     "fld    %%st(2)\n\t"
                     "fmull  _S4R_ExeImage+0x1C5D18\n\t"
                     "fmul   %%st(2), %%st\n\t"
                     "fld    %%st(1)\n\t"
                     "fmull  _S4R_ExeImage+0x1DC458\n\t" X87_FSUBP_ST1
                     "fsubl  _S4R_ExeImage+0x1DC450\n\t"
                     "calll  *%[ftol]\n\t"
                     "movl   %%eax, %[vy]\n\t"
                     "fildl  %[x]\n\t"
                     "fxch   %%st(2)\n\t"
                     "fmull  _S4R_ExeImage+0x1C5D18\n\t" X87_FSUBP_ST2
                     "fxch   %%st(1)\n\t"
                     "fmul   %%st(2), %%st\n\t"
                     "fsubl  _S4R_ExeImage+0x1DC440\n\t"
                     "fxch   %%st(1)\n\t"
                     "fmull  _S4R_ExeImage+0x1DC448\n\t" X87_FSUBP_ST1
                     "calll  *%[ftol]\n\t"
                     "movl   %%eax, %[vx]\n\t"
                     "fstp   %%st(0)\n\t"
                     : [vx] "=m"(*vx), [vy] "=m"(*vy)
                     : [x] "m"(*x), [y] "m"(*y), [ftol] "m"(kFtol)
                     : X87_CLOBBERS);
}

// Origin (inferred): compiler-generated from ordinary C++ (MSVC-style codegen: 2 _ftol calls for the float->int casts, x87 ops fmul/fild/fld/fsubp)
// Float->int: _ftol truncation (call 0x5B043E, 2x)
// Original 0x004E4CC2-0x004E4DA1 (68 insns, too long to list; end from ret + padding)
/* the followed object's cell minus its render height h (0x4E4CC2) */
static void ObjectCellToView(const int *x, const int *y, const int *h, int *vx, int *vy)
{
    __asm__ volatile("fildl  _S4R_ExeImage+0x26177C\n\t"
                     "fildl  %[y]\n\t"
                     "fld    %%st(1)\n\t"
                     "fmull  _S4R_ExeImage+0x1DC460\n\t"
                     "fld    %%st(2)\n\t"
                     "fmull  _S4R_ExeImage+0x1C5D18\n\t"
                     "fmul   %%st(2), %%st\n\t"
                     "fld    %%st(1)\n\t"
                     "fmull  _S4R_ExeImage+0x1DC458\n\t" X87_FSUBP_ST1
                     "fisubl %[h]\n\t"
                     "fsubl  _S4R_ExeImage+0x1DC450\n\t"
                     "calll  *%[ftol]\n\t"
                     "movl   %%eax, %[vy]\n\t"
                     "fildl  %[x]\n\t"
                     "fxch   %%st(2)\n\t"
                     "fmull  _S4R_ExeImage+0x1C5D18\n\t" X87_FSUBP_ST2
                     "fxch   %%st(1)\n\t"
                     "fmul   %%st(2), %%st\n\t"
                     "fxch   %%st(1)\n\t"
                     "fmull  _S4R_ExeImage+0x1DC448\n\t" X87_FSUBP_ST1
                     "fsubl  _S4R_ExeImage+0x1DC440\n\t"
                     "calll  *%[ftol]\n\t"
                     "movl   %%eax, %[vx]\n\t"
                     "fstp   %%st(0)\n\t"
                     : [vx] "=m"(*vx), [vy] "=m"(*vy)
                     : [x] "m"(*x), [y] "m"(*y), [h] "m"(*h), [ftol] "m"(kFtol)
                     : X87_CLOBBERS);
}

// Origin (inferred): compiler-generated from ordinary C++ (MSVC-style codegen: 2 _ftol calls for the float->int casts, x87 ops fmul/fild/fld/fsubp)
// Float->int: _ftol truncation (call 0x5B043E, 2x)
// Original listing 0x004E4DA7 (31 insns):
//  004E4DA7  fild dword ptr [esp + 0x10]
//  004E4DAB  fild dword ptr [0x66177c]
//  004E4DB1  mov dword ptr [esp + 0x20], eax
//  004E4DB5  fld st(0)
//  004E4DB7  fmul qword ptr [0x5dc460]
//  004E4DBD  fild dword ptr [esp + 0x14]
//  004E4DC1  fld st(3)
//  004E4DC3  fmul qword ptr [0x5c5d18]
//  004E4DC9  fsubp st(1)
//  004E4DCB  fmul st(2)
//  004E4DCD  fsub qword ptr [0x5dc440]
//  004E4DD3  fld st(1)
//  004E4DD5  fmul qword ptr [0x5dc448]
//  004E4DDB  fsubp st(1)
//  004E4DDD  call 0x5b043e
//  004E4DE2  fxch st(1)
//  004E4DE4  fmul qword ptr [0x5c5d18]
//  004E4DEA  mov esi, eax
//  004E4DEC  fmul st(2)
//  004E4DEE  fxch st(1)
//  004E4DF0  fmul qword ptr [0x5dc458]
//  004E4DF6  fsubp st(1)
//  004E4DF8  fsub qword ptr [0x5dc450]
//  004E4DFE  fisub dword ptr [esp + 0x20]
//  004E4E02  call 0x5b043e
//  004E4E07  mov edi, eax
//  004E4E09  mov eax, ebx
//  004E4E0B  sub eax, esi
//  004E4E0D  mov ebp, dword ptr [esp + 0x18]
//  004E4E11  cdq
//  004E4E12  fstp st(0)
/* the cell the object moves to, minus its render height h (0x4E4DA7); the terms in another order */
static void TargetCellToView(const int *x, const int *y, const int *h, int *vx, int *vy)
{
    __asm__ volatile("fildl  %[y]\n\t"
                     "fildl  _S4R_ExeImage+0x26177C\n\t"
                     "fld    %%st(0)\n\t"
                     "fmull  _S4R_ExeImage+0x1DC460\n\t"
                     "fildl  %[x]\n\t"
                     "fld    %%st(3)\n\t"
                     "fmull  _S4R_ExeImage+0x1C5D18\n\t" X87_FSUBP_ST1
                     "fmul   %%st(2), %%st\n\t"
                     "fsubl  _S4R_ExeImage+0x1DC440\n\t"
                     "fld    %%st(1)\n\t"
                     "fmull  _S4R_ExeImage+0x1DC448\n\t" X87_FSUBP_ST1
                     "calll  *%[ftol]\n\t"
                     "movl   %%eax, %[vx]\n\t"
                     "fxch   %%st(1)\n\t"
                     "fmull  _S4R_ExeImage+0x1C5D18\n\t"
                     "fmul   %%st(2), %%st\n\t"
                     "fxch   %%st(1)\n\t"
                     "fmull  _S4R_ExeImage+0x1DC458\n\t" X87_FSUBP_ST1
                     "fsubl  _S4R_ExeImage+0x1DC450\n\t"
                     "fisubl %[h]\n\t"
                     "calll  *%[ftol]\n\t"
                     "movl   %%eax, %[vy]\n\t"
                     "fstp   %%st(0)\n\t"
                     : [vx] "=m"(*vx), [vy] "=m"(*vy)
                     : [x] "m"(*x), [y] "m"(*y), [h] "m"(*h), [ftol] "m"(kFtol)
                     : X87_CLOBBERS);
}

// Origin (inferred): compiler-generated from ordinary C++ (MSVC-style codegen: 4 _ftol calls for the float->int casts, x87 ops fmul/fild/fstp)
// Float->int: _ftol truncation (call 0x5B043E, 4x)
// Original listing 0x004E4E14 (45 insns):
//  004E4E14  fild dword ptr [esp + 0x1c]
//  004E4E18  xor eax, edx
//  004E4E1A  sub eax, edx
//  004E4E1C  mov dword ptr [esp + 0x14], eax
//  004E4E20  mov eax, ebp
//  004E4E22  fild dword ptr [esp + 0x14]
//  004E4E26  sub eax, edi
//  004E4E28  cdq
//  004E4E29  fmul qword ptr [0x5dc438]
//  004E4E2F  xor eax, edx
//  004E4E31  sub eax, edx
//  004E4E33  cmp ebx, esi
//  004E4E35  mov dword ptr [esp + 0x18], eax
//  004E4E39  fmul st(1)
//  004E4E3B  jle 0x4e4e46
//  004E4E3D  call 0x5b043e
//  004E4E42  sub ebx, eax
//  004E4E44  jmp 0x4e4e4d
//  004E4E46  call 0x5b043e
//  004E4E4B  add ebx, eax
//  004E4E4D  fild dword ptr [esp + 0x18]
//  004E4E51  cmp ebp, edi
//  004E4E53  fmul qword ptr [0x5dc438]
//  004E4E59  fmul st(1)
//  004E4E5B  jle 0x4e4e68
//  004E4E5D  call 0x5b043e
//  004E4E62  fstp st(0)
//  004E4E64  sub ebp, eax
//  004E4E66  jmp 0x4e4e71
//  004E4E68  call 0x5b043e
//  004E4E6D  fstp st(0)
//  004E4E6F  add ebp, eax
//  004E4E71  mov dword ptr [esp + 0x18], ebp
//  004E4E75  mov ecx, dword ptr [esp + 0x18]
//  004E4E79  mov edx, dword ptr [0xa32a08]
//  004E4E7F  push ecx
//  004E4E80  push ebx
//  004E4E81  push edx
//  004E4E82  call dword ptr [0x5c1200]
//  004E4E88  pop edi
//  004E4E89  pop esi
//  004E4E8A  pop ebp
//  004E4E8B  pop ebx
//  004E4E8C  add esp, 0x14
//  004E4E8F  ret
/* (int)(d * (1/255.0) * progress) for both distances (0x4E4E14) */
static void StepTowards(const int *progress, const int *dx, const int *dy, int *sx, int *sy)
{
    __asm__ volatile("fildl  %[p]\n\t"
                     "fildl  %[dx]\n\t"
                     "fmull  _S4R_ExeImage+0x1DC438\n\t"
                     "fmul   %%st(1), %%st\n\t"
                     "calll  *%[ftol]\n\t"
                     "movl   %%eax, %[sx]\n\t"
                     "fildl  %[dy]\n\t"
                     "fmull  _S4R_ExeImage+0x1DC438\n\t"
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
#if S4R_PLAYER_MANACOPTERS
    /* not in the original: a player manacopter carries the Held flag and is no IMovingEntity; the view is on its sprite, which is drawn above its cell */
    if (game::cheats::PlayerManacopters::IsPlayerManacopter(*obj)) {
        game::CCameraFollow::ViewCellX() = pos.X();
        game::CCameraFollow::ViewCellY() = pos.Y();
        const int x = pos.X(), y = pos.Y();
        const int height = RenderHeightAt(x, y) + game::cheats::PlayerManacopters::SpriteLift(*obj);
        int viewX = 0, viewY = 0;
        ObjectCellToView(&x, &y, &height, &viewX, &viewY);
        engine::IGfxEngine::Current()->SetCameraViewPosition(viewX, viewY);
        return;
    }
#endif
    if ((unsigned)obj->HasFlag(ObjectFlags::Held) || !pos) {
        ViewOnStoredCell();
        return;
    }
    game::simulation::MovingEntity *moving =
        static_cast<game::simulation::MovingEntity *>(RTDynamicCast(obj, 0, game::RttiTypes::IEntity(), game::RttiTypes::IMovingEntity(), 0));
    int   h      = RenderHeightAt(pos.X(), pos.Y());
    game::CCameraFollow::ViewCellX() = obj->pos.X();
    game::CCameraFollow::ViewCellY() = obj->pos.Y();
    pos          = obj->pos;
    if (!::game::map::CFogging::Current()->CallIsCellVisible(pos.X(), pos.Y())) {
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

// Origin (inferred): compiler-generated from ordinary C++ (MSVC-style codegen: 1 _ftol calls for the float->int casts, x87 ops fild/fmul)
// Float->int: _ftol truncation (call 0x5B043E, 1x)
// Original listing 0x004CAF90 (21 insns):
//  004CAF90  sub esp, 8
//  004CAF93  mov eax, dword ptr [0xa32a04]
//  004CAF98  mov dword ptr [esp + 4], 0
//  004CAFA0  mov ecx, dword ptr [eax + 0x20]
//  004CAFA3  mov dword ptr [esp], ecx
//  004CAFA7  fild qword ptr [esp]
//  004CAFAB  fmul dword ptr [0x5d6548]
//  004CAFB1  call 0x5b043e
//  004CAFB6  mov edx, dword ptr [0x7b75bc]
//  004CAFBC  add edx, 0x708
//  004CAFC2  cmp edx, eax
//  004CAFC4  jae 0x4cafde
//  004CAFC6  mov dword ptr [0x7b75bc], eax
//  004CAFCB  mov eax, dword ptr [0x7d2080]
//  004CAFD0  push eax
//  004CAFD1  push 0x1bd
//  004CAFD6  call 0x4f5f40
//  004CAFDB  add esp, 8
//  004CAFDE  mov al, 1
//  004CAFE0  add esp, 8
//  004CAFE3  ret
bool CC_CDECL S4R_CheckPlayTimeReminder()
{
    long long tick = static_cast<unsigned>(game::CGameClock::Instance().GetTick());
    unsigned  sec;
    __asm__ volatile("fildll %[t]\n\t"
                     "fmuls  _S4R_ExeImage+0x1D6548\n\t" /* 0.071f: seconds per tick */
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
        sumStat = sumStat * 31 + ((const unsigned *)EXE_ADDRESS(0x007D1410))[i];
    S4R_Log("tick %u: seed %08X counter %u levels %08X words %08X stat %08X", tick, CGameType::Current()->random.seed, CGameType::Current()->random.counter, sumLevel,
            sumWord, sumStat);
}

bool CC_CDECL S4R_GameRun_Run()
{
    {
        unsigned counter = CGameType::Current()->random.counter, tick = static_cast<unsigned>(CGameType::Current()->tick), seed = CGameType::Current()->random.seed;
        if (STraceEntry *e = util::CTraceRing::Instance().Next()) {
            e->format = "==> GameRun::Run(): tick %u, seed 0x%08x, counter %u"; /* "==> GameRun::Run(): tick %u, seed 0x%08x, counter %u" */
            e->a      = tick;
            e->b      = seed;
            e->c      = counter;
        }
    }
    /* the rebuilt steps below are called through their original addresses, so S4REBUILD_SKIP can
       switch between the rebuilt and the original code */
    S4R_UpdateCamera(); /* 0x4E4BD0 */
    S4R_CheckPlayTimeReminder(); /* 0x4CAF90 */
    Trace("--> Logic::Update(): seed 0x%08x, counter %u"); /* "--> Logic::Update()" */
    S4R_CLogic_Update(CLogic::Current()); /* 0x4B2860 */
    Trace("--> AI::Update(): seed 0x%08x, counter %u"); /* "--> AI::Update()" */
    game::ai::CAIMain::Current()->Update(); /* 0x50AFC0, the AI manager's slot 6 */
    Trace("--> Tiling::Update(): seed 0x%08x, counter %u"); /* "--> Tiling::Update()" */
    game::map::CTiling::Tick();
    Trace("--> Script::Update(): seed 0x%08x, counter %u"); /* "--> Script::Update()" */
    CGameScriptManager::OfGameRun()->Update(static_cast<unsigned>(CGameType::Current()->tick));
    Trace("--> Animal::Update(): seed 0x%08x, counter %u"); /* "--> Animal::Update()" */
    game::animals::CAnimalManager::Instance().Update(); /* 0x415E80 */
    Trace("--> Sound::Update(): seed 0x%08x, counter %u"); /* "--> Sound::Update()" */
    resources::CSoundManager::Current()->Update(); /* CSoundManager.cpp */
    Trace("--> EcoSector::Update(): seed 0x%08x, counter %u"); /* "--> EcoSector::Update()" */
    game::ecosector::CEcoSectorManager::Instance().Update();
    Trace("--> Minimap::Update(): seed 0x%08x, counter %u"); /* "--> Minimap::Update()" */
    S4R_UpdatePlayerColors(); /* 0x4F0BC0 */
    Trace("--> Statistic::Update(): seed 0x%08x, counter %u"); /* "--> Statistic::Update()" */
    S4R_Statistic_Update((char *)&CStatistic::Instance());
    Trace("--> End of CGameRun::Run(): seed 0x%08x, counter %u"); /* "--> End of CGameRun::Run()" */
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
        e->format = "==> CGameRun::Exit()..."; /* "==> CGameRun::Exit()..." */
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
        game::roles::GoalTable::Current() = nullptr;
    }
    if (void *b = game::simulation::CMapObjectMgr::Current()) {
        static_cast<game::simulation::CMapObjectMgr *>(b)->Destruct();
        game_delete(b);
        game::simulation::CMapObjectMgr::Current() = nullptr;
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
    ::GameRunFlags::Byte7B8B64() = 0;
    return true;
}

/* 0x476CF0: an empty method of the object at *0xA32A2C (one argument) */
void CC_THISCALL S4R_Stub_00476CF0(void *self, unsigned arg) { (void)self; (void)arg; }
