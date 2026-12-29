/**
 * @file CStateGame_View.cpp
 * @brief CStateGame: the view, zoom, pause and the orders sent to the GUI controller
 * @details
 *   CStateGame's view: UpdateView (0x4CA8C0), CenterOn (0x4CAA30), ZoomUp / ZoomDown (0x4CA6C0, 0x4CA7C0: x87 code as
 *   the original's, event 0x25D), BorderScroll (0x4CA9B0), ResetViewRect (0x4CA9F0), TogglePause (0x4C6530),
 *   TicksAllowed (0x4C7520), SendOrder (0x4C65C0), ScreenToMinimap (0x4C6690).
 *   Checked: the view after wheel zoom in Romans 1 equals the original's (screenshots); seed traces identical.
 */

/*
 * CStateGame_View.cpp - CStateGame: the view (scroll offsets, zoom), pause and the orders sent to the GUI controller
 *
 * Called by CStateGame::HandleEvent (CStateGame_Input.cpp): zoom with the wheel and keys, scrolling, the minimap,
 * pause and the in-game GUI's commands.
 */
#include "s4.h"
#include "engine/IGuiEngine.hpp"
#include "util/Ftol.hpp"
#include "engine/IEventEngine.hpp"
#include "game/CGameType.hpp"
#include "game/states/CStateGame.hpp"
#include "CLogicRingBuffer.hpp"
#include "engine/IGfxEngine.hpp"
#include "engine/gfxengine/MapViewGeometry.hpp"
#include "game/CPlayerManager.hpp"
#include "game/misc/CPerformanceDisplay.hpp"
#include "config/CConfigManager.hpp"

using engine::CEvn_Event;
using engine::CEvn_Logic;
using ::game::CGameType;
using ::game::states::game::CStateGame;
using engine::IGfxEngine;



/* the zoom step: 5 * 5 * 5 * 5 * 32 per unit */
#define ZOOM_STEP 20000
#define ZOOM_MIN  0xE0000
#define ZOOM_MAX  0x480000

/* 0x4CA8C0: keep the scroll offsets inside the map (the limits scale with the zoom), then give the zoom and
   the offsets of the screen's top left corner to GfxEngine: the view is centred horizontally on a third
   of the width (the panel on the left) and vertically on the middle */
void CStateGame::UpdateView()
{
    int z    = Zoom() >> 16;
    int minY = MapH() * z;
    if (ViewY() < minY) {
        ViewY() = minY;
    } else {
        int maxY = MapW() * z;
        maxY     = (maxY - (maxY >> 31)) >> 1;
        if (ViewY() > maxY)
            ViewY() = maxY;
    }
    int minX = minY - ViewY();
    if (ViewX() < minX) {
        ViewX() = minX;
    } else {
        int maxX = MapW() * z - ViewY();
        if (ViewX() > maxX)
            ViewX() = maxX;
    }
    int w = engine::IGfxEngine::Current()->GetOutputWidth();
    int h = engine::IGfxEngine::Current()->GetOutputHeight();
    int third = (int)(((long long)w * 0x55555556LL) >> 32);
    third += (unsigned)third >> 31;
    int offX = ViewX() - third;
    int offY = ViewY() - ((h - (h >> 31)) >> 1);
    engine::IGfxEngine::Current()->SetTriangleSize(Zoom());
    engine::IGfxEngine::Current()->SetScrollOffsets(offX, offY);
}

/* 0x4CAA30 (ret 8): put a map position in the middle of the screen */
void CStateGame::CenterOn(int mapX, int mapY)
{
    int offX, offY;
    IGfxEngine::GetScreenOffsetsByMapIndices(mapX, mapY, offX, offY);
    int w = engine::IGfxEngine::Current()->GetOutputWidth();
    ViewX() += offX - ((w - (w >> 31)) >> 1);
    int h = engine::IGfxEngine::Current()->GetOutputHeight();
    ViewY() += offY - ((h - (h >> 31)) >> 1);
    UpdateView();
}

// Origin (inferred): compiler-generated from ordinary C++: fild qword/fidiv, fmul, _ftol in CStateGame::ZoomUp/ZoomDown (0x4CA6C0)
// Float to int: _ftol truncation
/* after a change of the zoom: the scroll offsets scale with it. The x87 code is the original's (the rounding
   must be the same): offset = ftol(offset * (new / old)). */
static void ScaleOffsets(CStateGame *g, unsigned long long newZoom, bool signedDword, int oldZoom)
{
    int ox = g->ViewX(), oy = g->ViewY(), nx, ny;
    if (signedDword) {
        int nz = (int)newZoom;
        __asm__ volatile("fildl   %[nz]\n\t"
                         "fidivl  %[old]\n\t"
                         "fildl   %[ox]\n\t"
                         "fmul    %%st(1), %%st\n\t"
                         "calll   *%[ftol]\n\t"
                         "movl    %%eax, %[nx]\n\t"
                         "fildl   %[oy]\n\t"
                         "fmul    %%st(1), %%st\n\t"
                         "calll   *%[ftol]\n\t"
                         "movl    %%eax, %[ny]\n\t"
                         "fstp    %%st(0)\n\t"
                         : [nx] "=m"(nx), [ny] "=m"(ny)
                         : [nz] "m"(nz), [old] "m"(oldZoom), [ox] "m"(ox), [oy] "m"(oy), [ftol] "m"(kFtol)
                         : "eax", "edx", "ecx", "st", "st(1)", "memory", "cc");
    } else {
        __asm__ volatile("fildll  %[nz]\n\t"
                         "fidivl  %[old]\n\t"
                         "fildl   %[ox]\n\t"
                         "fmul    %%st(1), %%st\n\t"
                         "calll   *%[ftol]\n\t"
                         "movl    %%eax, %[nx]\n\t"
                         "fildl   %[oy]\n\t"
                         "fmul    %%st(1), %%st\n\t"
                         "calll   *%[ftol]\n\t"
                         "movl    %%eax, %[ny]\n\t"
                         "fstp    %%st(0)\n\t"
                         : [nx] "=m"(nx), [ny] "=m"(ny)
                         : [nz] "m"(newZoom), [old] "m"(oldZoom), [ox] "m"(ox), [oy] "m"(oy), [ftol] "m"(kFtol)
                         : "eax", "edx", "ecx", "st", "st(1)", "memory", "cc");
    }
    g->ViewX() = nx;
    g->ViewY() = ny;
}

// Origin (inferred): compiler-generated from ordinary C++: fild qword and fmul by a double, _ftol in ZoomUp/ZoomDown (0x4CA6C0)
// Float to int: _ftol truncation
/* 0x5D90B0 of the original: 1 / (ZOOM_MAX - ZOOM_MIN) scaled to the event's range (the exact bits) */
static const double kZoomFraction = 0x1.b9611a7b9611ap-16;

/* event 0x25D: the zoom as a fraction of its range, lParam = ftol((zoom - min) * kZoomFraction) */
static void SendZoomEvent(CStateGame *g, bool signedDword)
{
    long long span = (long long)(unsigned)(g->Zoom() - ZOOM_MIN);
    unsigned  param;
    __asm__ volatile("fildll %[s]\n\t"
                     "fmull  %[scale]\n\t"
                     "calll  *%[ftol]\n\t"
                     : "=a"(param)
                     : [s] "m"(span), [ftol] "m"(kFtol), [scale] "m"(kZoomFraction)
                     : "edx", "ecx", "st", "memory", "cc");
    (void)signedDword;
    CEvn_Event ev(engine::EvnEventType::kZoom, 0, param);
    engine::IEventEngine::Current()->SendAMessage(ev);
}

/* 0x4CA6C0 (ret 4) */
void CStateGame::ZoomUp(int steps)
{
    int      oldZoom = Zoom();
    unsigned nz      = (unsigned)(oldZoom + steps * ZOOM_STEP);
    if (nz > ZOOM_MAX)
        nz = ZOOM_MAX;
    ScaleOffsets(this, nz, false, oldZoom);
    Zoom() = (int)nz;
    UpdateView();
    SendZoomEvent(this, false);
}

/* 0x4CA7C0 (ret 4) */
void CStateGame::ZoomDown(int steps)
{
    int oldZoom = Zoom();
    int nz      = oldZoom - steps * ZOOM_STEP;
    if (nz < ZOOM_MIN)
        nz = ZOOM_MIN;
    ScaleOffsets(this, (unsigned long long)(unsigned)nz, true, oldZoom);
    Zoom() = nz;
    UpdateView();
    SendZoomEvent(this, true);
}

/* not in the original (the mouse wheel there calls ZoomUp / ZoomDown only). The screen point that ZoomUp / ZoomDown
   leave in place is (left border + width / 3, height / 2), see UpdateView. The offsets are scaled about (x, y) instead,
   from their values before the zoom, since UpdateView may have clamped them after scaling about the other point */
void CStateGame::ZoomAt(int steps, int x, int y)
{
    const int       oldZoom = Zoom();
    const int       viewX = ViewX(), viewY = ViewY();
    if (steps > 0)
        ZoomUp(steps);
    else
        ZoomDown(-steps);
    if (Zoom() == oldZoom)
        return;
    /* floating point: the product overflows 32 bit, and the DLL has no 64 bit division */
    const double ratio = (double)Zoom() / oldZoom;
    const int dx = x - engine::gfxengine::MapViewGeometry::LeftGuiBorderWidth() - engine::IGfxEngine::Current()->GetOutputWidth() / 3;
    const int dy = y - engine::IGfxEngine::Current()->GetOutputHeight() / 2;
    ViewX() = (int)((viewX + dx) * ratio) - dx;
    ViewY() = (int)((viewY + dy) * ratio) - dy;
    UpdateView();
}

/* 0x4CA9B0: +0xB4 / +0xB8 are the border scroll directions set by the mouse position (x: 2 = right, other
   non-zero = left; y: 4 = down, other non-zero = up); the speed is the setting at 0x7B8D78 */
void CStateGame::BorderScroll()
{
    int dx = *(int *)((char *)this + 0xB4);
    int dy = *(int *)((char *)this + 0xB8);
    if (dx)
        ViewX() += (dx == 2) ? ::config::CConfigManager::ScrollStep() : -::config::CConfigManager::ScrollStep();
    if (dy)
        ViewY() += (dy == 4) ? ::config::CConfigManager::ScrollStep() : -::config::CConfigManager::ScrollStep();
    UpdateView();
}

/* 0x4CA9F0 */
void CStateGame::ResetViewRect()
{
    int *r = ViewRect();
    r[0]   = 0xD2;
    r[1]   = 0;
    r[2]   = engine::IGfxEngine::Current()->GetOutputWidth();
    r[3]   = engine::IGfxEngine::Current()->GetOutputHeight();
}

/* 0x4C6530: not allowed in a network game that sends its sync data. Pausing shows the arrow cursor (shape
   0x1F) and stops the GUI's input; resuming brings both back. */
uint8_t CStateGame::TogglePause()
{
    if (SendSync())
        return NoTicks();
    bool    pause = !NoTicks();
    uint8_t flag2 = *((uint8_t *)this + 0x48);
    NoTicks()     = pause;
    *((uint8_t *)this + 0x48) = !flag2;
    if (pause) {
        ::game::misc::CPerformanceDisplay::Reset(); /* rebuild only */
        CStateGame::SavedCursor() = engine::IGfxEngine::Current()->GetCursorShape();
        engine::IGfxEngine::Current()->SetCursorShape(true, engine::CursorShape::Sleep);
        engine::IGuiEngine::Current()->EnableEventInput(false);
    } else {
        engine::IGuiEngine::Current()->EnableEventInput(true);
        engine::IGfxEngine::Current()->SetCursorShape(true, CStateGame::SavedCursor());
    }
    return NoTicks();
}

/* 0x4C7520 (this = the game clock *0xA32A04): the game ticks unless paused, the session is of type 4, a sync
   sender is not more than 0x348 ticks behind the clock, or the clock's flag is set */
bool CStateGame::TicksAllowed()
{
    if (NoTicks())
        return false;
    CGameType *clock = (CGameType *)Session20();
    if (clock->IsType4())
        return false;
    if (SendSync() && Tick0xDC() + 0x348 >= (unsigned)clock->tick)
        return false;
    if (clock->Flag67())
        return false;
    return true;
}

/* 0x4C65C0 (ret 0x18): a command of the local GUI into the logic ring (this + 0xB0, its slot 1) */
void CStateGame::SendOrder(int type, unsigned a, unsigned b, int player, int c18, int c1c)
{
    if (NoTicks() || !::game::CPlayerManager::Info(player).active)
        return;
    CEvn_Logic ev((unsigned)type, a, (uint8_t)player);
    ev.lParam  = b;
    ev.logic18 = (unsigned)c18;
    ev.logic1c = (uint16_t)c1c;
    LogicRing()->PutTailEntry(&ev);
}

/* 0x4C6690 (ret 8): a point of the minimap (the diamond with its top at the panel's top) to cell
   coordinates (0..0xA0), false outside */
bool CStateGame::ScreenToMinimap(const int *pt, int *out)
{
    int y = pt[1] - 8;
    int x = pt[0] - 0xF;
    if (y > 0xA0)
        return false;
    x += -((0xA0 - y) >> 1);
    if (x > 0xA0 || x < 0 || y < 0)
        return false;
    if (out) {
        out[0] = x;
        out[1] = y;
    }
    return true;
}

void CC_THISCALL S4R_CStateGame_UpdateView(CStateGame *self) { self->UpdateView(); }
void CC_THISCALL S4R_CStateGame_CenterOn(CStateGame *self, int mapX, int mapY) { self->CenterOn(mapX, mapY); }

/* 0x004CAAA0 (thiscall, no argument; ret 0): Timed = 1; the time stamp at +0xD4 = timeGetTime(); the cursor shape is set to
   0 with the cursor shown. The eax left by the stdcall call is not a value of the original's, so void. */
void CStateGame::Begin()
{
    Timed() = 1;
    StartTime() = timeGetTime();
    engine::IGfxEngine::Current()->SetCursorShape(true, engine::CursorShape::Arrow);
}

void CC_THISCALL S4R_CStateGame_Begin(CStateGame *self)
{
    self->Begin();
    S4R_NO_TAIL_JUMP();
}
void CC_THISCALL S4R_CStateGame_ZoomUp(CStateGame *self, int steps) { self->ZoomUp(steps); }
void CC_THISCALL S4R_CStateGame_ZoomDown(CStateGame *self, int steps) { self->ZoomDown(steps); }
double CC_THISCALL S4R_CStateGame_ZoomScale(CStateGame *self) { const double r = self->ZoomScale(); S4R_NO_TAIL_JUMP(); return r; }
void CC_THISCALL S4R_CStateGame_ResetViewRect(CStateGame *self) { self->ResetViewRect(); }
void CC_THISCALL S4R_CStateGame_BorderScroll(CStateGame *self) { self->BorderScroll(); }
uint8_t CC_THISCALL S4R_CStateGame_TogglePause(CStateGame *self) { return self->TogglePause(); }
bool CC_THISCALL S4R_CStateGame_TicksAllowed(CStateGame *self) { return self->TicksAllowed(); }

/* 0x4c73d0 */
bool CStateGame::ClockRunning()
{
    return !RightDragScrolling() && !NoTicks();
}
bool CC_THISCALL S4R_CStateGame_ClockRunning(CStateGame *self) { return self->ClockRunning(); }
void CC_THISCALL S4R_CStateGame_SendOrder(CStateGame *self, int type, unsigned a, unsigned b, int player, int c18, int c1c)
{
    self->SendOrder(type, a, b, player, c18, c1c);
}
bool CC_STDCALL S4R_CStateGame_ScreenToMinimap(const int *pt, int *out) { return CStateGame::ScreenToMinimap(pt, out); }
