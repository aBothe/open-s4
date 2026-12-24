/**
 * @file CStateGame_Input.cpp
 * @brief CStateGame, CTextMsgHandler: the events of the running game
 * @details
 *   CStateGame::HandleEvent (0x4C75F0): every event of the running game. Mouse: selection frame, orders, drag and
 *   centre scrolling, minimap, wheel zoom. Keys: scrolling, zoom, speed, groups, graphics mode, quick save, cheats.
 *   The panel commands, chat, and the session events (sync checks, network chat, time adjustment, saving, dropped
 *   players). The functions it calls are original.
 */

/*
 * CStateGame_Input.cpp - CStateGame::HandleEvent (0x4C75F0): every event the running game receives
 *
 * Input (mouse, keyboard, wheel), commands of the in-game GUI and of the game session (other players
 * leaving, the random seed, results). Event types 0x191-0x1E8 and 0x1389-0x13BC go to the GUI
 * controller at this+0xB0. The game logic the cases call (selection, orders, view) is still original.
 */
#include "s4.h"
#include "util/SAppGlobals.hpp"
#include "engine/IGuiEngine.hpp"
#include "util/Ftol.hpp"
#include "game/objects/CBuilding.hpp"
#include "engine/IEventEngine.hpp"
#include "game/ai/CAIMain.hpp"
#include "game/net/CGameHost.hpp"
#include "game/CGameType.hpp"
#include "game/CGameClock.hpp"
#include "game/CHJBMgr.hpp"
#include "game/net/CNetGame.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "game/states/CStateGame.hpp"
#include "game/states/GameEventType.hpp"
#include "game/statistics/CStatistic.hpp"
#include "game/CTextMsgHandler.hpp"
#include "util/CTraceRing.hpp"
#include "engine/IGfxEngine.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/CEndStatistic.hpp"
#include "game/savegame/CStateLoadGame.hpp"
#include "game/objects/ObjectKind.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/simulation/CMapObjectMgr.hpp"
#include "game/map/CFogging.hpp"
#include "game/CPlayerManager.hpp"
#include "config/CConfigManager.hpp"
#include "game/states/CStateEndStatistic.hpp"

using game::simulation::ObjectFlags;

static_assert(EVENT_GAME_RESULT == (unsigned)::game::states::game::GameEventType::GameResult,
              "EVENT_GAME_RESULT (CStateGame.hpp) and GameEventType::GameResult must match");

using game::simulation::CObjectList;

using ::game::simulation::CBuilding;
using engine::CEvn_Event;
using engine::CEvn_Logic;
using ::game::net::CGameHost;
using ::game::CGameType;
using ::game::CHJBMgr;
using ::game::net::CNetGame;
using ::game::buildings::CBuildingLists;
using ::game::states::game::CStateGame;
using ::game::statistics::CStatistic;
using ::game::CTextMsgHandler;
using util::CTraceRing;
using engine::IGfxEngine;
using msvc6::MsvcString;
using msvc6::MsvcWString;
using ::game::simulation::ObjectBase;
using ::game::simulation::ObjectKind;

/* ------------------------------------------------------------------------ */
/* game data used here                                                       */
/* ------------------------------------------------------------------------ */


/* imports of the C runtime and of BB_Support, through the game's IAT */
#define crt_wcslen         ((size_t (CC_CDECL *)(const wchar_t *))IAT_PTR(0x005C1794))
#define crt_wcstombs       ((size_t (CC_CDECL *)(char *, const wchar_t *, size_t))IAT_PTR(0x005C1728))
#define crt_mbsstr         ((unsigned char *(CC_CDECL *)(const unsigned char *, const unsigned char *))IAT_PTR(0x005C1734))
#define crt_mbsupr         ((unsigned char *(CC_CDECL *)(unsigned char *))IAT_PTR(0x005C1720))
#define BBSupportDbgReport ((int (CC_STDCALL *)(int, const char *, unsigned, const char *))IAT_PTR(0x005C1054))

/* original functions still called */


static void *NetSession() { return *(void **)((char *)::game::net::CNetGame::Current() + 8); }

/* the ANSI form of a player's name, converted as the original does it: the length is taken from
   one copy of the name and the characters from a second one */
static size_t PlayerNameAnsi(char *buf, int player)
{
    MsvcWString a, b;
    S4R_PlayerRecordName(&a, player);
    const wchar_t *forLength = a.CStr();
    S4R_PlayerRecordName(&b, player);
    size_t n = crt_wcstombs(buf, b.CStr(), crt_wcslen(forLength));
    b.Free();
    a.Free();
    buf[n] = 0;
    return n;
}

/* the object of the table if it is a building (ObjectKind::Building), else NULL */
static ::game::simulation::CBuilding *ObjectIfBuilding(int id)
{
    ::game::simulation::ObjectBase *o = CObjectList::Instance()[id];
    return o && o->kind == ::game::simulation::ObjectKind::Building ? (::game::simulation::CBuilding *)o : NULL;
}

/* ------------------------------------------------------------------------ */
/* the cases                                                                 */
/* ------------------------------------------------------------------------ */

/* 0x37: the game result; wParam = winning team, lParam = text ids (low: won, high: lost) */
static void OnGameResult(CStateGame *self, const CEvn_Event *ev)
{
    char *me = (char *)self;
    if (*(int *)(me + 0x70) == 5 || me[0x54])
        return;
    *(unsigned *)(me + 0x58) = ev->wParam;
    me[0x54]                  = 1;
    if (((CGameType *)(me + 0x20))->IsType4())
        return;
    engine::IGuiEngine::Current()->SelectControl(0, 0x263, true);
    engine::IGuiEngine::Current()->SelectControl(8, 0x3A2, true);
    unsigned color = ::game::CPlayerManager::Info(::game::CPlayerManager::LocalPlayer()).colour;
    if ((unsigned)::game::CPlayerManager::Team(::game::CPlayerManager::LocalPlayer()) == ev->wParam) {
        ((void (CC_THISCALL *)(void *, int))VFUNC(::game::map::CFogging::Current(), 10))(::game::map::CFogging::Current(), 1);
        S4R_SendCommand(engine::EvnEventType::kShowNotice, 1);
        unsigned text = ev->lParam;
        CTextMsgHandler::ShowMessage(text ? (int)(text & 0xFFFF) : 0x8CF, color, 1);
    } else {
        if (me[0x84])
            ((void (CC_THISCALL *)(void *, int))VFUNC(::game::map::CFogging::Current(), 10))(::game::map::CFogging::Current(), 1);
        S4R_SendCommand(engine::EvnEventType::kShowNotice, 0);
        unsigned text = ev->lParam;
        CTextMsgHandler::ShowMessage(text ? (int)(text >> 16) : 0x78E, color, 1);
    }
    /* the session value of the first player in the winning team */
    int value = 0, team = *(int *)(me + 0x58) - 1;
    for (int i = 0; i < ::game::CPlayerManager::NumPlayers(); i++) {
        if (::game::CGameSettings::Current()->m_team[i] == team) {
            value = ::game::CGameSettings::Current()->m_dbPlayerId[i];
            break;
        }
    }
    ((CGameHost *)NetSession())->SendGameResult(value);
    ::game::statistics::CStatistic::Instance().CopyStartValues();
}

/* 0x38: a player has left; wParam = player */
static void OnPlayerLeft(const CEvn_Event *ev)
{
    int p = (int)ev->wParam;
    if (p == ::game::CPlayerManager::LocalPlayer()) {
        CTextMsgHandler::ShowMessage(0x8CE, ::game::CPlayerManager::Info(p).colour, 1);
    } else {
        char name[0x10]; /* the original's buffer: 16 bytes */
        PlayerNameAnsi(name, p);
        CTextMsgHandler::ShowMessageFmt(0x8D1, ::game::CPlayerManager::Info(ev->wParam).colour, 0, 1, name);
    }
    ::game::CPlayerManager::Info(ev->wParam).active = 0;
    int type = ::game::CPlayerManager::Info(ev->wParam).type;
    if (type == 2 || type == 3)
        ::game::ai::CAIMain::Current()->PlayerRemoved((int)ev->wParam); /* slot 8 */
    ::game::statistics::CStatistic::Instance().CopyStartValues();
    /* stop the settlers of kinds 1..0x52 (not 0x2e-0x30) of that player */
    for (int kind = 1; kind < 0x53; kind++) {
        if (kind == 0x2E || kind == 0x2F || kind == 0x30)
            continue;
        for (::game::simulation::CBuilding *o = ObjectIfBuilding(CBuildingLists::Instance().FirstObject((int)ev->wParam, kind)); o;
             o = ObjectIfBuilding(o->nextInList)) {
            if (o->HasFlag(ObjectFlags::Working)) {
                ::game::roles::IBuildingRole *role = o->role;
                ((void (CC_THISCALL *)(void *))VFUNC(role, 8))(role);
            }
        }
    }
}

/* 0x39: a computer player takes over; wParam = player */
static void OnAITakesOver(CStateGame *self, const CEvn_Event *ev)
{
    char name[0x24];
    PlayerNameAnsi(name, (int)ev->wParam);
    ::game::info::CPlayerInfo &pl = ::game::CPlayerManager::Info(ev->wParam);
    pl.type = 2;
    MsvcWString prefixed;
    MSVCP60_WConcat(&prefixed, (const wchar_t *)0x006523A0 /* L"(AI) " */, &pl.name);
    pl.name.Assign(prefixed);
    prefixed.Free();
    CTextMsgHandler::ShowMessageFmt(0x8D2, ::game::CPlayerManager::Info(ev->wParam).colour, 0, 1, name);
    self->FillOptions();
    int p = (int)ev->wParam;
    if (::game::CPlayerManager::Info(p).active)
        ::game::ai::CAIMain::Current()->PlayerAdded(p); /* slot 7 */
}

// Origin (inferred): compiler-generated from ordinary C++: fild qword, fmul/fidiv, _ftol in CStateGame::HandleEvent (0x4C75F0)
// Float to int: _ftol truncation
/* 0x12: zoom; lParam = new zoom step. The view position is scaled with the zoom. Written with the
   original's x87 instructions and its _ftol (0x5B043E), so the rounding is the same */
static void OnZoom(CStateGame *self, const CEvn_Event *ev)
{
    char     *me = (char *)self;
    long long v  = (unsigned)ev->lParam;
    int       step;
    __asm__ volatile("fildll %[v]\n\t"
                     "fmull  %[k]\n\t"
                     "calll  *%[ftol]\n\t"
                     : "=a"(step)
                     : [v] "m"(v), [k] "m"(*(const double *)0x005D90A8), [ftol] "m"(kFtol)
                     : "edx", "ecx", "st", "memory");
    int       zoom = 0xE0000 - step;
    long long z    = (unsigned)zoom;
    /* ratio = zoom / old zoom (+0x3c); x (+0x34) and y (+0x38) *= ratio */
    __asm__ volatile("fildll %[z]\n\t"
                     "fidivl 0x3c(%[me])\n\t"
                     "fildl  0x34(%[me])\n\t"
                     "fmul   %%st(1), %%st\n\t"
                     "calll  *%[ftol]\n\t"
                     "movl   %%eax, 0x34(%[me])\n\t"
                     "fildl  0x38(%[me])\n\t"
                     "fmul   %%st(1), %%st\n\t"
                     "calll  *%[ftol]\n\t"
                     "movl   %%eax, 0x38(%[me])\n\t"
                     "fstp   %%st(0)\n\t"
                     :
                     : [z] "m"(z), [me] "r"(me), [ftol] "m"(kFtol)
                     : "eax", "edx", "ecx", "st", "st(1)", "memory");
    *(int *)(me + 0x3C) = zoom;
    self->UpdateView();
}

/* the selection frame being dragged (screen coordinates), all zero when there is none */


#define SG_INT(off)  (*(int *)(me + (off)))
#define SG_BYTE(off) (*(uint8_t *)(me + (off)))

static void GuiInput(CStateGame *self, bool on)
{
    engine::IGuiEngine::Current()->EnableEventInput(on);
    self->GuiInputEnabled() = on;
}

/* the mouse orders of the selection, sent to the GUI controller (the handlers are original). The names come from the
   arguments: a click carries the key flags and a map point, a frame its corner and the press point. The drag order
   0x1DF sends the frame's two corners while the left button is held (a guess from its use in OnMouseMove). */
static constexpr unsigned kOrderSelectClick     = 0x1DD; /* a = key flags, b = map point (y << 16 | x) */
static constexpr unsigned kOrderSelectFrame     = 0x1DE; /* a = corner (y << 16 | x), b = press point */
static constexpr unsigned kOrderSelectFrameDrag = 0x1DF; /* a = map point of the cursor, b = map point of the press */
static constexpr unsigned kOrderFrameCtrlFlag   = 0x80000000u; /* bit of a frame order while ctrl is held (wParam & 8) */

/* 0x07: left button down; lParam = y << 16 | x */
static void OnLeftDown(CStateGame *self, CEvn_Event *ev)
{
    char *me = (char *)self;
    if (self->NoTicks())
        return;
    self->LeftButtonDown() = 1;
    if (self->RightButtonDown()) {
        /* right button held too: scroll mode with a fixed cursor in the screen centre */
        if (self->RightDragScrolling()) {
            engine::IGfxEngine::Current()->FixCursor(false, false);
            ev->lParam = self->RightPressY() << 16 | self->RightPressX();
            ClientToScreen(util::SAppGlobals::MainWindow(), (POINT *)&self->RightPressX());
            SetCursorPos(self->RightPressX(), self->RightPressY());
            self->RightDragScrolling() = 0;
        }
        engine::IGfxEngine::Current()->FixCursor(true, true);
        self->LeftPressX() = ev->lParam & 0xFFFF;
        self->LeftPressY() = ev->lParam >> 16;
        self->ScrollCentreX() = engine::IGfxEngine::Current()->GetOutputWidth() / 2;
        self->ScrollCentreY() = engine::IGfxEngine::Current()->GetOutputHeight() / 2;
        ClientToScreen(util::SAppGlobals::MainWindow(), (POINT *)&self->ScrollCentreX());
        SetCursorPos(self->ScrollCentreX(), self->ScrollCentreY());
        self->CentreScrolling() = 1;
        return;
    }
    int pt[2] = {(int)(ev->lParam & 0xFFFF), (int)(ev->lParam >> 16)}, map[2];
    if (CStateGame::ScreenToMinimap(pt, map)) {
        /* click on the minimap: centre the view there */
        if (self->GuiInputEnabled())
            GuiInput(self, false);
        int scale     = SG_INT(0x3C) >> 16;
        self->MinimapDragging() = 1;
        SG_INT(0x34)  = (int)((unsigned)(scale * map[0] * SG_INT(0x28)) / 160);
        SG_INT(0x38)  = (int)((unsigned)(scale * map[1] * SG_INT(0x28)) / 160);
        SG_INT(0x34) -= SG_INT(0x38) / 2;
        SG_INT(0x38) /= 2;
        self->UpdateView();
        self->LeftButtonDown() = 0;
        return;
    }
    /* start of a click or of a selection frame */
    self->LeftPressX() = pt[0];
    SetCapture(util::SAppGlobals::MainWindow());
    if (self->GuiInputEnabled())
        GuiInput(self, false);
    self->LeftPressY() = pt[1];
    engine::IGfxEngine::Current()->DrawRectangle(NULL, 0);
}

/* the end of the scroll mode with both buttons (shared by 0x08 and 0x0A) */
static void EndCentreScroll(CStateGame *self)
{
    self->CentreScrolling() = 0;
    engine::IGfxEngine::Current()->FixCursor(false, false);
    ClientToScreen(util::SAppGlobals::MainWindow(), (POINT *)&self->LeftPressX());
    SetCursorPos(self->LeftPressX(), self->LeftPressY());
    ReleaseCapture();
}

/* 0x08: left button up; wParam = key flags (8 = ctrl), lParam = y << 16 | x */
static void OnLeftUp(CStateGame *self, const CEvn_Event *ev)
{
    char *me = (char *)self;
    if (self->NoTicks())
        return;
    self->RightButtonDown() = 0;
    self->MinimapDragging() = 0;
    self->LeftButtonDown() = 0;
    if (self->CentreScrolling()) {
        /* end of the scroll mode: the cursor goes back to where it was */
        EndCentreScroll(self);
        return;
    }
    ReleaseCapture();
    if (!self->GuiInputEnabled())
        GuiInput(self, true);
    self->LeftButtonDown() = 0;
    int x = (int)(ev->lParam & 0xFFFF), y = (int)(ev->lParam >> 16);
    if (x < SG_INT(0xBC))
        x = SG_INT(0xBC);
    int      type;
    unsigned a, b;
    if ((unsigned)abs(x - self->LeftPressX()) <= 4 && (unsigned)abs(y - self->LeftPressY()) <= 4) {
        /* a click: the map point under the press position */
        int mapX = y, mapY = 0;
        engine::IGfxEngine::Current()->GetClosestMapPoint(self->LeftPressX(), self->LeftPressY(), mapX, mapY);
        type = kOrderSelectClick;
        a    = ev->wParam;
        b    = (mapY & 0xFFFF) << 16 | (mapX & 0xFFFF);
    } else {
        /* a selection frame from the press position to here */
        engine::IGfxEngine::Current()->DrawRectangle(NULL, 0);
        b    = (unsigned)(uint16_t)self->LeftPressY() << 16 | (uint16_t)self->LeftPressX();
        a    = (unsigned)((y < 0 ? 0 : y) & 0xFFFF) << 16 | ((x < 0 ? 0 : x) & 0xFFFF);
        if (ev->wParam & 8)
            a |= kOrderFrameCtrlFlag;
        type = kOrderSelectFrame;
    }
    if (CStateGame::SelRect().top + CStateGame::SelRect().right + CStateGame::SelRect().bottom + CStateGame::SelRect().left == 0 && type == 0x1DE)
        return;
    self->SendOrder(type, a, b, ::game::CPlayerManager::LocalPlayer(), 0, 0);
    CStateGame::SelRect().top = CStateGame::SelRect().right = CStateGame::SelRect().bottom = CStateGame::SelRect().left = 0;
}


static bool Within4(int a, int b) { return (unsigned)abs(a - b) <= 4; }

/* the map point under a screen position, packed y << 16 | x */
static unsigned MapPointAt(int x, int y, int &mapX, int &mapY)
{
    engine::IGfxEngine::Current()->GetClosestMapPoint(x, y, mapX, mapY);
    return (mapY & 0xFFFF) << 16 | (mapX & 0xFFFF);
}

/* 0x05: mouse move; lParam = y << 16 | x */
static void OnMouseMove(CStateGame *self, const CEvn_Event *ev)
{
    char *me = (char *)self;
    int   x = (int)(ev->lParam & 0xFFFF), y = (int)(ev->lParam >> 16);
    if ((int16_t)y < 0)
        y = 0;
    if ((int16_t)x < 0)
        x = 0;
    SG_INT(0x40) = x;
    SG_INT(0x44) = y;
    if (self->MinimapDragging()) {
        /* dragging on the minimap */
        int pt[2] = {x, y}, map[2];
        CStateGame::ScreenToMinimap(pt, map);
        return;
    }
    if (self->CentreScrolling()) {
        /* both buttons: vertical movement zooms, the cursor stays in the centre */
        POINT p = {0, y};
        ClientToScreen(util::SAppGlobals::MainWindow(), &p);
        int d = p.y - self->ScrollCentreY();
        if (d > 0) {
            self->ZoomDown(d / 4);
            SetCursorPos(self->ScrollCentreX(), self->ScrollCentreY());
        }
        if (d < 0) {
            self->ZoomUp(-(d / 4));
            SetCursorPos(self->ScrollCentreX(), self->ScrollCentreY());
        }
        return;
    }
    if (self->LeftButtonDown()) {
        /* left button held: the selection frame */
        if (Within4(x, self->LeftPressX()) && Within4(y, self->LeftPressY()))
            return;
        if (x < SG_INT(0xBC))
            x = SG_INT(0xBC);
        CStateGame::SelRect().left   = self->LeftPressX();
        CStateGame::SelRect().bottom = y;
        CStateGame::SelRect().top    = self->LeftPressY();
        CStateGame::SelRect().right  = x;
        if (engine::IGfxEngine::Current()->GetCursorShape() != 3 && engine::IGfxEngine::Current()->GetCursorShape() != 6 &&
            engine::IGfxEngine::Current()->GetCursorShape() != 7 && engine::IGfxEngine::Current()->GetCursorShape() != 4)
            engine::IGfxEngine::Current()->DrawRectangle(&CStateGame::SelRect(), IGfxEngine::ConvertRgbToHicol(0xFF, 0xFF, 0xFF));
        int      mapX, mapY;
        unsigned from = MapPointAt(self->LeftPressX(), self->LeftPressY(), mapX, mapY);
        unsigned to   = MapPointAt(x, y, mapX, mapY);
        self->SendOrder(kOrderSelectFrameDrag, to, from, ::game::CPlayerManager::LocalPlayer(), 0, 0);
        return;
    }
    if (self->RightButtonDown()) {
        /* right button held: drag scrolling, the cursor is kept in the centre */
        if (::config::CConfigManager::BorderScroll() && ::config::CConfigManager::Fullscreen())
            return;
        if (!self->RightDragScrolling()) {
            if (Within4(x, self->RightPressX()) && Within4(y, self->RightPressY()))
                return;
            self->RightDragScrolling() = 1;
            engine::IGfxEngine::Current()->FixCursor(true, false);
            POINT p;
            GetCursorPos(&p);
            ScreenToClient(util::SAppGlobals::MainWindow(), &p);
            self->RightPressX() = p.x;
            self->RightPressY() = p.y;
            self->ScrollCentreX() = engine::IGfxEngine::Current()->GetOutputWidth() / 2;
            self->ScrollCentreY() = engine::IGfxEngine::Current()->GetOutputHeight() / 2;
            p.x          = self->ScrollCentreX();
            p.y          = self->ScrollCentreY();
            ClientToScreen(util::SAppGlobals::MainWindow(), &p);
            SetCursorPos(p.x, p.y);
            return;
        }
        int dx = x - self->ScrollCentreX(), dy = y - self->ScrollCentreY();
        int w = engine::IGfxEngine::Current()->GetOutputWidth(), h = engine::IGfxEngine::Current()->GetOutputHeight();
        if (x > w || y > h) {
            /* bug of the original kept: the centre is given in client coordinates without
               ClientToScreen, so in a window the cursor lands off the window centre */
            SetCursorPos(w / 2, h / 2);
            return;
        }
        SG_INT(0x34) += dx;
        SG_INT(0x38) += dy;
        self->UpdateView();
        if (x != self->ScrollCentreX() || y != self->ScrollCentreY()) {
            POINT p = {self->ScrollCentreX(), self->ScrollCentreY()};
            ClientToScreen(util::SAppGlobals::MainWindow(), &p);
            SetCursorPos(p.x, p.y);
        }
        return;
    }
    /* no button: the scroll direction at the screen border */
    SG_INT(0xB4) = 0;
    SG_INT(0xB8) = 0;
    if (x == 0)
        SG_INT(0xB4) = 1;
    else if (x == SG_INT(0xC4) - 1)
        SG_INT(0xB4) = 2;
    if (y == 0)
        SG_INT(0xB8) = 3;
    else if (y == SG_INT(0xC8) - 1)
        SG_INT(0xB8) = 4;
}

/* 0x09: right button down; returns false when the click went to the minimap */
static bool OnRightDown(CStateGame *self, const CEvn_Event *ev)
{
    char *me = (char *)self;
    if (self->NoTicks())
        return true;
    int pt[2] = {(int)(ev->lParam & 0xFFFF), (int)(ev->lParam >> 16)}, map[2];
    if (CStateGame::ScreenToMinimap(pt, map)) {
        /* order to the minimap position */
        int scale = SG_INT(0x3C) >> 16, k = SG_INT(0x28) * scale;
        int mx = (int)((unsigned)(map[0] * k) / 160) / scale;
        int my = (int)((unsigned)(map[1] * k) / 160) / scale;
        if (!(mx > 0 && my > 0))
            mx = my = 0;
        self->SendOrder(0x1E0, ev->wParam, (unsigned)(my & 0xFFFF) << 16 | (mx & 0xFFFF), ::game::CPlayerManager::LocalPlayer(), 0, 0);
        /* bug of the original kept: handled, but reported as not handled */
        return false;
    }
    self->RightButtonDown() = 1;
    if (self->LeftButtonDown()) {
        /* left button held too: scroll mode with a fixed cursor in the screen centre */
        CStateGame::SelRect().top = CStateGame::SelRect().right = CStateGame::SelRect().bottom = CStateGame::SelRect().left = 0;
        engine::IGfxEngine::Current()->FixCursor(true, true);
        self->LeftPressX() = pt[0];
        self->LeftPressY() = pt[1];
        self->ScrollCentreX() = engine::IGfxEngine::Current()->GetOutputWidth() / 2;
        self->ScrollCentreY() = engine::IGfxEngine::Current()->GetOutputHeight() / 2;
        ClientToScreen(util::SAppGlobals::MainWindow(), (POINT *)&self->ScrollCentreX());
        SetCursorPos(self->ScrollCentreX(), self->ScrollCentreY());
        self->CentreScrolling() = 1;
        return true;
    }
    SetCapture(util::SAppGlobals::MainWindow());
    if (self->GuiInputEnabled())
        GuiInput(self, false);
    self->RightPressX() = ev->lParam & 0xFFFF;
    self->RightPressY() = ev->lParam >> 16;
    return true;
}

/* 0x0E: mouse wheel; wParam = delta << 16 | key flags. Five zoom steps per notch */
static void OnWheel(CStateGame *self, const CEvn_Event *ev)
{
    if (self->NoTicks())
        return;
    int16_t delta = (int16_t)(ev->wParam >> 16);
    /* bug of the original kept: the shift flag (4) is tested, but both branches do the same */
    if (delta > 0)
        self->ZoomUp(delta / 120 * 5);
    else
        self->ZoomDown(-delta / 120 * 5);
}

/* 0x0A: right button up: an order to the map point where the button was pressed */
static void OnRightUp(CStateGame *self, const CEvn_Event *ev)
{
    if (self->NoTicks() || !self->RightButtonDown())
        return;
    self->RightButtonDown() = 0;
    self->LeftButtonDown() = 0;
    if (self->CentreScrolling()) {
        EndCentreScroll(self);
        return;
    }
    ReleaseCapture();
    if (!self->GuiInputEnabled())
        GuiInput(self, true);
    if (self->RightDragScrolling()) {
        /* end of drag scrolling: the cursor goes back to where it was */
        self->RightDragScrolling() = 0;
        engine::IGfxEngine::Current()->FixCursor(false, false);
        ClientToScreen(util::SAppGlobals::MainWindow(), (POINT *)&self->RightPressX());
        SetCursorPos(self->RightPressX(), self->RightPressY());
        return;
    }
    int mapX, mapY;
    if (engine::IGfxEngine::Current()->GetClosestMapPoint(self->RightPressX(), self->RightPressY(), mapX, mapY) < 0 || mapX <= 0 || mapY <= 0)
        mapX = mapY = 0;
    unsigned flags = ev->wParam;
    if (flags == 0x18)
        flags = 0x10;
    self->SendOrder(0x1E0, flags, (unsigned)(mapY & 0xFFFF) << 16 | (mapX & 0xFFFF), ::game::CPlayerManager::LocalPlayer(), 0, 0);
}

/* 0x28: rebuild the list of the saves of this kind of game (cursor shape 4 meanwhile), then tell the GUI */
static void OnSave()
{
    int shape = engine::IGfxEngine::Current()->GetCursorShape();
    engine::IGfxEngine::Current()->SetCursorShape(true, 4);
    S4R_BuildSaveList(::game::CGameSettings::Current()->m_gameMode, ::game::CGameSettings::Current()->m_campaign, 0);
    engine::IGfxEngine::Current()->SetCursorShape(true, shape);
    S4R_SendCommand(engine::EvnEventType::kPanelRefresh, 0, 0x007B65F0);
}

/* the game session sends a CEvn_Logic to the players in the mask (bit n = player n + 1) */

/* panel commands 0x26b (open) / 0x26c (refresh) with a pointer to the panel's data in this object */
static void PanelMessage(char *me, unsigned type, int dataOffset) { S4R_SendCommand(type, 0, (unsigned)(uintptr_t)(me + dataOffset)); }

/* 0x1F: a setting of the panel at +0xe4 changed; wParam = which, lParam = value */
static void OnPanelSetting(CStateGame *self, const CEvn_Event *ev)
{
    char *me = (char *)self;
    switch (ev->wParam) {
    case 0:
        SG_INT(0xF0) = ev->lParam;
        break;
    case 1:
        SG_INT(0xF8) = ev->lParam;
        if (ev->lParam != 0)
            SG_INT(0xF0) = 0;
        break;
    case 2:
        SG_INT(0x100) = ev->lParam;
        break;
    case 3:
        SG_INT(0x108) = ev->lParam;
        break;
    case 4:
        if (!S4R_CheckGfxMode(ev->lParam)) {
            self->FillOptions();
            PanelMessage(me, engine::EvnEventType::kPanelOpen, 0xE4);
            return;
        }
        SG_INT(0xE8) = ev->lParam;
        break;
    }
    self->ApplyOptions();
    S4R_SendCommand(0x11);
    self->FillOptions();
    PanelMessage(me, engine::EvnEventType::kPanelOpen, 0xE4);
}


/* 0x24: choose the chat recipients; wParam 1 = own team, 2 = enemies, else everybody human */
static void OnChatRecipients(CStateGame *self, const CEvn_Event *ev)
{
    char *me     = (char *)self;
    int   mask   = 0;
    int   myTeam = ::game::CPlayerManager::Team(::game::CPlayerManager::LocalPlayer());
    for (int p = 1; p <= ::game::CPlayerManager::NumPlayers(); p++) {
        if (::game::CPlayerManager::LocalPlayer() == p || ::game::CPlayerManager::Info(p).type == 2 || ::game::CPlayerManager::Info(p).type == 3)
            continue;
        bool to;
        switch (ev->wParam) {
        case 1: to = ::game::CPlayerManager::Team(p) == myTeam; break;
        case 2: to = ::game::CPlayerManager::Team(p) != myTeam; break;
        default: to = true; break;
        }
        mask |= to ? 1 << (p - 1) : 0;
    }
    CStateGame::ChatMask() = mask;
    self->FillOptions();
    PanelMessage(me, engine::EvnEventType::kPanelOpen, 0x148);
}

/* the cheat code table (object at *0x629bcc) and its "enabled" override (-1 = ask the table) */
/* takes the std::string by value and destroys it */
static void SendChat(const MsvcString *text)
{
    /* bug of the original kept: the text is copied with strcpy into a fixed stack buffer */
    char buf[0x764];
    strcpy(buf, text->CStr());
    unsigned   len = (unsigned)strlen(buf) + 1;
    CEvn_Logic ev(0xFA5, 0, (uint8_t)::game::CPlayerManager::LocalPlayer());
    ev.logic18 = (unsigned)(uintptr_t)buf;
    ev.logic1c = (uint16_t)len;
    CNetGame::Current()->SendTo(&ev, (uint8_t)(1 << (::game::CPlayerManager::LocalPlayer() - 1) | CStateGame::ChatMask()));
}

/* 0x26: a line typed into the chat; wParam = std::string *. Lines starting with '!' are cheats */
static void OnChatText(CStateGame *self, const CEvn_Event *ev)
{
    char             *me  = (char *)self;
    const MsvcString *str = (const MsvcString *)(uintptr_t)ev->wParam;
    if (!str || str->len == 0) {
        /* bug of the original kept: an empty line is sent as chat, and a NULL string crashes here */
        SendChat(str);
        return;
    }
    const char *text = str->CStr();
    if (!text || text[0] != '!') {
        SendChat(str);
        return;
    }
    if (::game::CHJBMgr::Current()->IsCommand(text)) {
        /* a cheat code of the table */
        bool allowed = ::game::CHJBMgr::CheatsAllowed() >= 0 ? ::game::CHJBMgr::CheatsAllowed() > 0
                                            : ::game::CHJBMgr::Current()->Validate();
        if (allowed &&
            ::game::CHJBMgr::Current()->IsSecretName(&::game::CGameSettings::Current()->m_playerName[::game::CPlayerManager::LocalPlayer() - 1]) &&
            !((CGameType *)(me + 0x20))->Flag67()) {
            self->SendOrder(0x1E8, 0, 0, ::game::CPlayerManager::LocalPlayer(), 0, 0);
            return;
        }
        SG_BYTE(CSTATEGAME_CHEATS_ACTIVE_OFFSET) = 0;
        CTextMsgHandler::ShowText((const char *)0x0065238C /* "Cheats deactivated!" */, 9, 0, 0, 0);
        return;
    }
    if (SG_BYTE(0x84)) {
        SendChat(str);
        return;
    }
    if (strcmp(text, "!incubation2") == 0) {
        if (SG_BYTE(CSTATEGAME_CHEATS_ACTIVE_OFFSET)) {
            SG_BYTE(CSTATEGAME_CHEATS_ACTIVE_OFFSET) = 0;
            CTextMsgHandler::ShowText((const char *)0x0065238C /* "Cheats deactivated!" */, 9, 0, 0, 0);
        } else {
            SG_BYTE(CSTATEGAME_CHEATS_ACTIVE_OFFSET) = 1;
            CTextMsgHandler::ShowText((const char *)0x00652378 /* "Cheats activated!" */, 9, 0, 0, 0);
        }
        return;
    }
    if (!SG_BYTE(CSTATEGAME_CHEATS_ACTIVE_OFFSET))
        return;
    MsvcString copy;
    copy.allocator = str->allocator;
    copy.ptr = NULL;
    copy.len = 0;
    copy.res = 0;
    MSVCP60_AssignStr(&copy, str, 0, MSVCP60_npos);
    self->CheatCommand(copy);
}

/* 0x25: leave the chat: the event itself goes to all other players as 0xfa4 */
static void OnChatLeave(CEvn_Event *ev)
{
    CEvn_Logic *lev = (CEvn_Logic *)ev;
    lev->type       = 0xFA4;
    lev->player     = (uint8_t)::game::CPlayerManager::LocalPlayer();
    CNetGame::Current()->SendTo(lev, (uint8_t)~(1 << (::game::CPlayerManager::LocalPlayer() - 1)));
}

/* an event with the "handled" flag set, as some cases send it */
static void SendHandled(unsigned type)
{
    CEvn_Event ev(type, 0, 0);
    ev.handled = 1;
    engine::IEventEngine::Current()->SendAMessage(ev);
}

/* a CEvn_Logic of the local player through the event engine */
static void SendLogic(unsigned type, unsigned wParam, unsigned lParam = 0)
{
    CEvn_Logic ev(type, wParam, (uint8_t)::game::CPlayerManager::LocalPlayer());
    ev.lParam = lParam;
    engine::IEventEngine::Current()->SendAMessage(ev);
}

/* the start position of the local player */
static void SendGoHome() { S4R_SendCommand(0x13, (unsigned)::game::CPlayerManager::Info(::game::CPlayerManager::LocalPlayer()).field0C, (unsigned)::game::CPlayerManager::Info(::game::CPlayerManager::LocalPlayer()).field08); }


/* 0x0D: a character typed */
static bool OnChar(CStateGame *self, const CEvn_Event *ev)
{
    switch (ev->wParam) {
    case 'H':
    case 'h':
        SendGoHome();
        return true;
    case 'P':
    case 'p':
        self->TogglePause();
        return true;
    case ' ':
        CTextMsgHandler::ActivateLast();
        return true;
    }
    return false;
}

/* the end of many key cases (and case 0x14): Tab without modifiers, else not handled */
static bool TabOrUnhandled(const CEvn_Event *ev)
{
    if (ev->wParam != VK_TAB || ev->lParam != 0)
        return false;
    S4R_SendCommand(0x6B);
    return true;
}

/* F2, F3, F4: graphics mode 1, 2, 3 */
static bool SetGfxMode(CStateGame *self, int mode)
{
    char *me = (char *)self;
    if (self->LeftButtonDown() || self->RightButtonDown())
        return false;
    if (!S4R_CheckGfxMode(mode) || ::config::CConfigManager::GfxMode() == mode)
        return true;
    ::config::CConfigManager::GfxMode() = static_cast<engine::GfxResolutionMode>(mode);
    S4R_SaveGameSettings();
    SendHandled(0x11);
    self->FillOptions();
    PanelMessage(me, engine::EvnEventType::kPanelOpen, 0xE4);
    return true;
}

/* 0x0B: key down; wParam = virtual key, lParam = modifier flags (4 = shift, 8 = ctrl) */
static bool OnKeyDown(CStateGame *self, const CEvn_Event *ev)
{
    char    *me   = (char *)self;
    unsigned key  = ev->wParam;
    int      step = ::config::CConfigManager::ScrollStep();
    switch (key) {
    case VK_PAUSE:
        self->TogglePause();
        return true;
    case VK_F12:
        SG_BYTE(0x1C) = 1; /* catch up with the session */
        return true;
    case VK_LEFT:
    case VK_RIGHT:
    case VK_UP:
    case VK_DOWN:
        /* six scroll steps */
        for (int i = 0; i < 6; i++) {
            step = ::config::CConfigManager::ScrollStep();
            if (key == VK_LEFT)
                SG_INT(0x34) -= step;
            else if (key == VK_RIGHT)
                SG_INT(0x34) += step;
            else if (key == VK_UP)
                SG_INT(0x38) -= step;
            else
                SG_INT(0x38) += step;
        }
        self->UpdateView();
        return TabOrUnhandled(ev);
    case VK_BACK:
        self->SendOrder(0x19F, (ev->lParam >> 2 & 1) != 0, 0, ::game::CPlayerManager::LocalPlayer(), 0, 0);
        return TabOrUnhandled(ev);
    case VK_DELETE:
        /* with cheats on: ctrl+Delete ends the game */
        if (!SG_BYTE(CSTATEGAME_CHEATS_ACTIVE_OFFSET))
            return TabOrUnhandled(ev);
        if (ev->lParam & 8)
            S4R_SendCommand(0x17);
        return true;
    case VK_NUMPAD1:
    case VK_NUMPAD2:
    case VK_NUMPAD3:
    case VK_NUMPAD4:
    case VK_NUMPAD5:
    case VK_NUMPAD6:
        /* game speed; above 3 only with cheats, never in game type 2 */
        if (::game::CGameSettings::Current() && ::game::CGameSettings::Current()->m_gameMode != 2 && (SG_BYTE(CSTATEGAME_CHEATS_ACTIVE_OFFSET) || key <= VK_NUMPAD3))
            ::game::states::game::CStateGame::GameSpeed() = (int)key - 0x60;
        return TabOrUnhandled(ev);
    case VK_HOME:
        SendGoHome();
        return true;
    case VK_PRIOR:
    case VK_SUBTRACT:
        self->ZoomUp(5);
        return TabOrUnhandled(ev);
    case VK_NEXT:
    case VK_ADD:
        self->ZoomDown(5);
        return TabOrUnhandled(ev);
    case VK_TAB:
        if (ev->lParam != 0)
            return TabOrUnhandled(ev);
        S4R_SendCommand(0x6B, 1);
        return true;
    case 'S':
        /* ctrl+S: quick save */
        if (!CStateGame::Current() || !CStateGame::Current()->TicksAllowed() || !(ev->lParam & 8))
            return TabOrUnhandled(ev);
        if (SG_BYTE(0x84))
            SG_BYTE(0xE0) = 1; /* sent by CStateGame::Run with the next tick */
        else
            S4R_SendCommand(0x29, 1);
        return true;
    case VK_F2:
        return SetGfxMode(self, 1);
    case VK_F3:
        return SetGfxMode(self, 2);
    case VK_F4:
        return SetGfxMode(self, 3);
    case '0': case '1': case '2': case '3': case '4':
    case '5': case '6': case '7': case '8': case '9': {
        /* settler groups: ctrl = define, twice within 6 ticks = jump there, else select */
        if (SG_BYTE(0xD8))
            return false;
        unsigned group = key == '0' ? 10 : key - '0';
        if (ev->lParam & 8) {
            SendLogic(0x1D6, group);
            return true;
        }
        if ((ev->lParam & 0x1C) == 0 && (unsigned)SG_INT(0xCC) == group &&
            SG_INT(0xD0) > ((CGameHost *)NetSession())->Tick() - 6) {
            SendLogic(0x1D9, group);
            return true;
        }
        SendLogic(0x1D8, group, ev->lParam >> 2 & 1);
        SG_INT(0xCC) = (int)group;
        SG_INT(0xD0) = ((CGameHost *)NetSession())->Tick();
        return true;
    }
    }
    return TabOrUnhandled(ev);
}

/* ------------------------------------------------------------------------ */
/* events of the game session                                                */
/* ------------------------------------------------------------------------ */

#define BBSupportIsDevelopmentMachine ((bool (CC_STDCALL *)(void))IAT_PTR(0x005C1048))

/* both sides still in the game? (the sender of the event and the local player) */
static bool BothActive(const CEvn_Event *ev)
{
    return ::game::CPlayerManager::Info(((const CEvn_Logic *)ev)->player).active && ::game::CPlayerManager::Info(::game::CPlayerManager::LocalPlayer()).active;
}

/* 0xFA3 / 0xFA6: a checksum of another player; the first one seen is kept, a different one later
   means the game is out of sync: message, trace, dump of the trace rings */
static void CheckSync(unsigned *kept, const CEvn_Event *ev, DWORD *time, const char *trace)
{
    if (*kept == 0) {
        *kept = ev->wParam;
        return;
    }
    if (ev->wParam == *kept)
        return;
    *time = timeGetTime();
    CTextMsgHandler::ShowText((const char *)0x00652350 /* "DESYNC: Game not synchronized anymore!" */, 0, 0, 0, 1);
    BBSupportTracePrintF(3, trace);
    if (BBSupportIsDevelopmentMachine()) {
        CTraceRing::Instance().Dump(0x80000001, 0);
        CTraceRing::Evaluation().Dump(0x80000001, 0);
    }
    CTraceRing::Instance().Stop();
    CTraceRing::Evaluation().Stop();
    S4R_Stub_00476CF0(::game::simulation::CMapObjectMgr::Current(), 0x80000003);
}

/* 0xFA5: a chat line of another player: "[team] name: text" */
static void OnChatReceived(const CEvn_Event *ev)
{
    const CEvn_Logic *lev = (const CEvn_Logic *)ev;
    /* bug of the original: the prefix is not terminated before its strlen, so the original's limit
       of the text depended on stack contents; the buffer is zeroed here, giving the intended limit */
    char buf[0x284] = {0};
    buf[0] = '[';
    buf[1] = (char)('0' + ::game::CPlayerManager::Team(lev->player));
    buf[2] = ']';
    buf[3] = ' ';
    MsvcWString name;
    S4R_PlayerRecordName(&name, lev->player);
    size_t n = crt_wcstombs(buf + 4, name.CStr(), 0xA0) + 4;
    name.Free();
    if (n == (size_t)-1) /* bug of the original kept: checked after adding 4, so it never matches */
        CTextMsgHandler::ShowText((const char *)(uintptr_t)lev->logic18, ::game::CPlayerManager::Info(lev->player).colour, 0, 0, 0);
    buf[n++] = ':';
    buf[n++] = ' ';
    char  *text  = (char *)(uintptr_t)lev->logic18;
    size_t limit = 0x200 - strlen(buf);
    if (strlen(text) > limit)
        text[limit] = 0;
    strcpy(buf + n, text);
    CTextMsgHandler::ShowChat(buf, ::game::CPlayerManager::Info(lev->player).colour);
}

/* 0xFA9: the address of a player (wParam) is lParam; on a change every remote human player whose
   address is not local is dropped */
static void OnPlayerAddress(const CEvn_Event *ev)
{
    int *known = ::game::CGameSettings::Current()->m_aiSinceTick + ev->wParam;
    if (*known == -1) {
        *known = (int)ev->lParam;
        return;
    }
    if ((unsigned)*known == ev->lParam)
        return;
    for (int i = 0; i < 8; i++) {
        if (::game::CGameSettings::Current()->m_playerType[i] != 1)
            continue;
        unsigned ip  = (unsigned)::game::CGameSettings::Current()->m_address[i];
        char    *net = (char *)::game::net::CNetGame::Current();
        bool     local = net[0x0C] ? ((CGameHost *)*(void **)(net + 8))->IsLocalAddress(ip) != 0 : ip == 0x0100007F;
        if (local)
            continue;
        MsvcString text;
        (::game::net::CNetGame::Current())->AddressText(&text, (unsigned)::game::CGameSettings::Current()->m_address[i]);
        S4R_Trace((const char *)0x0065229C /* "Connectionloss: Removing Player index%i, with ip %s" */, i, text.CStr());
        text.Free();
        ((CGameHost *)NetSession())->DropPlayer(::game::CGameSettings::Current()->m_address[i]);
    }
}

#define crt_Xlen               ((void (CC_CDECL *)(void))IAT_PTR(0x005C1560))
#define MSVCP60_StrConcat       ((MsvcString * (CC_CDECL *)(MsvcString *, const MsvcString *, const char *))IAT_PTR(0x005C14C0))
#define MSVCP60_Eos             ((void (CC_THISCALL *)(MsvcString *, unsigned))IAT_PTR(0x005C1548))

// Origin (inferred): compiler-generated from ordinary C++: fild qword of the tick, fmul, _ftol, store to the save time (0x4CA01B)
// Float to int: _ftol truncation
/* 0x29 / 0xFA8: save the game; wParam 1 = quick save. Multiplayer quick saves are named after the
   map, single player ones "QuickSave.exe"; other saves use the name in 0x7b65fc */
static void OnSaveGame(CStateGame *self, const CEvn_Event *ev)
{
    char *me = (char *)self;
    {
        long long t = static_cast<unsigned>(::game::CGameClock::Instance().GetTick());
        int       v;
        __asm__ volatile("fildll %[t]\n\t"
                         "fmuls  %[k]\n\t"
                         "calll  *%[ftol]\n\t"
                         : "=a"(v)
                         : [t] "m"(t), [k] "m"(*(const float *)0x005D6548), [ftol] "m"(kFtol)
                         : "edx", "ecx", "st", "memory");
        CStateGame::SaveTime() = v;
    }
    int shape = engine::IGfxEngine::Current()->GetCursorShape();
    engine::IGfxEngine::Current()->SetCursorShape(true, 4);
    MsvcString name;
    name.InitEmpty();
    if (ev->wParam == 1) {
        if (SG_BYTE(0x84)) {
            char buf[0x400];
            strcpy(buf, ::game::CGameSettings::Current()->m_mapFile.CStr());
            /* bug of the original kept: for a map name shorter than ".MAP" this points before buf */
            crt_mbsupr((unsigned char *)buf + strlen(buf) - strlen(".MAP"));
            if (unsigned char *ext = crt_mbsstr((unsigned char *)buf, (const unsigned char *)0x00652828 /* ".MAP" */))
                *ext = 0;
            MsvcString path;
            path.InitEmpty();
            path.Assign(buf);
            /* the file-name object of the end statistic (Obj65D6D0) */
            void *fileNames = ::game::states::menus::CStateEndStatistic::Obj65D6D0();
            ((void (CC_THISCALL *)(void *, MsvcString *))VFUNC(fileNames, 13))(fileNames, &path);
            strcpy(buf, path.CStr());
            /* the part after the last '\' */
            const char *file = buf;
            if (unsigned char *p = crt_mbsstr((unsigned char *)buf, (const unsigned char *)0x00652298 /* "\\" */)) {
                for (;;) {
                    p++;
                    if (*p == 0) {
                        file = buf;
                        break;
                    }
                    file = (const char *)p;
                    p    = crt_mbsstr(p, (const unsigned char *)0x00652298);
                    if (!p)
                        break;
                }
            }
            name.Assign(file);
            /* name += ".exe", as VC6 inlines it */
            const char *exe = (const char *)0x005D9090;
            unsigned    add = (unsigned)strlen(exe);
            if (MSVCP60_npos - name.len <= add)
                crt_Xlen();
            if (add) {
                unsigned len = name.len + add;
                if (MSVCP60_Grow(&name, len, false)) {
                    memcpy(name.ptr + name.len, exe, add);
                    MSVCP60_Eos(&name, len);
                }
            }
            path.Free();
        } else {
            name.Assign((const char *)0x005D9098 /* "QuickSave.exe" */);
        }
    } else {
        MsvcString full;
        MSVCP60_StrConcat(&full, &::game::states::menus::CStateLoadGame::SaveName(), (const char *)0x005D9090 /* ".exe" */);
        name.Assign(full);
        full.Free();
    }
    engine::IGuiEngine::Current()->SelectControl(0, 0x263, true);
    engine::IGuiEngine::Current()->SelectControl(8, 0x3A0, true);
    S4R_Trace((const char *)0x00652280 /* "StateGameII: Saving %s" */, name.CStr());
    if (!S4R_WriteSave(&name)) {
        CTextMsgHandler::ShowMessage(0x9E4, 0, 1);
    } else {
        SG_INT(0xDC) = ::game::CGameType::Current()->tick;
        CTextMsgHandler::ShowMessage(0x7A5, 0, 1);
    }
    S4R_BuildSaveList(::game::CGameSettings::Current()->m_gameMode, ::game::CGameSettings::Current()->m_campaign, 0);
    S4R_SendCommand(engine::EvnEventType::kPanelOpen, 0, 0x007B65F0);
    engine::IGfxEngine::Current()->SetCursorShape(true, shape);
    SG_INT(0x04) = (int)timeGetTime() + 0x47;
    name.Free();
}

/* ------------------------------------------------------------------------ */
/* CStateGame::HandleEvent                                                   */
/* ------------------------------------------------------------------------ */

/* rebuild addition, not in the original: logs a mouse button event and its screen position.
 * lParam = y << 16 | x, as for the handlers above; the position is client coordinates. */
static void LogMouseClick(const char *kind, const CEvn_Event *ev)
{
    S4R_Log("mouse click: %s at x=%d y=%d", kind, (int)(int16_t)(ev->lParam & 0xFFFF), (int)(int16_t)(ev->lParam >> 16));
}


/* the GUI controller at +0xb0 handles the event types of its range; vfunc 1 = HandleEvent */
static void ToGuiController(CStateGame *self, const CEvn_Event *ev, unsigned line, const char *msg)
{
    void *ctl = *(void **)((char *)self + 0xB0);
    if (!((bool (CC_THISCALL *)(void *, const CEvn_Event *))VFUNC(ctl, 1))(ctl, ev) &&
        BBSupportDbgReport(1, (const char *)0x00652408 /* source file of StateGameII.cpp */, line, msg) == 1)
        __debugbreak();
}

/* most cases are handled (true); false lets the state handler pass the event on */
bool CStateGame::HandleEvent(const CEvn_Event *cev)
{
    /* some cases change the event they get (as the original does) */
    CEvn_Event *ev = const_cast<CEvn_Event *>(cev);
    char       *me = (char *)this;
    unsigned    type = ev->type;
    if (type > 0x190 && type < 0x1E9) {
        ToGuiController(this, ev, 0x113, (const char *)0x00652450 /* "Internal error (L1)- aborting! ..." */);
        return true;
    }
    if (type > 0x1388 && type < 0x13BD) {
        ToGuiController(this, ev, 0x12C, (const char *)0x006523AC /* "Internal error (L2)- aborting! ..." */);
        return true;
    }
    switch (static_cast<GameEventType>(type)) {
    case GameEventType::ResetView:
        ResetViewRect();
        return false;
    case GameEventType::MouseMove: OnMouseMove(this, ev); return true;
    case GameEventType::LeftButtonDown: LogMouseClick("left button down", ev); OnLeftDown(this, ev); return true;
    case GameEventType::LeftButtonUp: LogMouseClick("left button up", ev); OnLeftUp(this, ev); return true;
    case GameEventType::RightButtonDown: LogMouseClick("right button down", ev); return OnRightDown(this, ev);
    case GameEventType::RightButtonUp: LogMouseClick("right button up", ev); OnRightUp(this, ev); return true;
    case GameEventType::KeyDown: return OnKeyDown(this, ev);
    case GameEventType::Char: return OnChar(this, ev);
    case GameEventType::Wheel: OnWheel(this, ev); return true;
    case GameEventType::Zoom: OnZoom(this, ev); return true;
    case GameEventType::CenterView:
        CenterOn((int)ev->lParam, (int)ev->wParam);
        return true;
    case GameEventType::Tab: return TabOrUnhandled(ev);
    case GameEventType::EndGame:
        EndRequested() = 1; /* CStateGame::Run ends the game with the next tick */
        return true;
    case GameEventType::OptionsFill:
        FillOptions();
        PanelMessage(me, engine::EvnEventType::kPanelRefresh, 0xE4);
        return true;
    case GameEventType::PanelButton1B: PanelMessage(me, engine::EvnEventType::kPanelRefresh, 0x110); return true;
    case GameEventType::PanelButton1C: PanelMessage(me, engine::EvnEventType::kPanelRefresh, 0x128); return true;
    case GameEventType::PanelButton1D: PanelMessage(me, engine::EvnEventType::kPanelRefresh, 0x13C); return true;
    case GameEventType::PanelButton1E: PanelMessage(me, engine::EvnEventType::kPanelRefresh, 0x148); return true;
    case GameEventType::PanelSetting: OnPanelSetting(this, ev); return true;
    case GameEventType::ApplyAllOptions:
        ApplyOptions();
        ApplySoundOptions();
        return true;
    case GameEventType::ApplyOptions: ApplyOptions(); return true;
    case GameEventType::ApplyOptionsMsgs:
        ApplyOptions();
        CTextMsgHandler::SetMaxMessages(SG_INT(0x144));
        CTextMsgHandler::PurgeUnclassified();
        return true;
    case GameEventType::ApplyOptionsFill:
        ApplyOptions();
        FillOptions();
        PanelMessage(me, engine::EvnEventType::kPanelOpen, 0x148);
        return true;
    case GameEventType::ChatRecipients: OnChatRecipients(this, ev); return true;
    case GameEventType::ChatLeave: OnChatLeave(ev); return true;
    case GameEventType::ChatText: OnChatText(this, ev); return true;
    case GameEventType::Save: OnSave(); return true;
    case GameEventType::SaveGame: OnSaveGame(this, ev); return true;
    case GameEventType::NoOp2A: return true;
    case GameEventType::GameResult: OnGameResult(this, ev); return true;
    case GameEventType::PlayerLeft: OnPlayerLeft(ev); return true;
    case GameEventType::AITakesOver: OnAITakesOver(this, ev); return true;
    case GameEventType::ClassMask:
        S4R_ApplyClassMask(ev->wParam);
        return true;
    case GameEventType::ShowMessage:
        if (ev->wParam == 0)
            CTextMsgHandler::ShowMessageFmt(0x8CC, 0, 1, 1);
        return true;
    case GameEventType::SessionDropPlayer:
        ((CGameHost *)NetSession())->DropPlayer(::game::CPlayerManager::Info(((CEvn_Logic *)ev)->player).netAddress);
        return true;
    case GameEventType::SessionRandomSync:
        if (BothActive(ev))
            CheckSync((unsigned *)&Field10(), ev, &CStateGame::DesyncTimeRandom(),
                      (const char *)0x00652310 /* "DESYNC: ... (random check failed)!" */);
        return true;
    case GameEventType::ChatReceived: OnChatReceived(ev); return true;
    case GameEventType::SessionUpdateSync:
        if (BothActive(ev) && SendSync())
            CheckSync((unsigned *)&Field18(), ev, &CStateGame::DesyncTimeUpdate(),
                      (const char *)0x006522D0 /* "DESYNC: ... (update check failed)!" */);
        return true;
    case GameEventType::SessionTimeAdjust:
        /* the session moves the frame time */
        NextFrameTime() += ev->wParam;
        S4R_Trace((const char *)0x00652254 /* "StateGame: Time adjusted from network! %d" */, ev->wParam);
        return true;
    case GameEventType::SessionSaveGame: OnSaveGame(this, ev); return true;
    case GameEventType::SessionPlayerAddress: OnPlayerAddress(ev); return true;
    }
    return false;
}

bool CC_THISCALL S4R_CStateGame_HandleEvent(CStateGame *self, const CEvn_Event *ev) { return self->CStateGame::HandleEvent(ev); }
