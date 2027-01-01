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
#include "util/BoundedCopy.hpp"
#include "msvc6.h"
#include "game/CGameRun.hpp"
#include "game/CGameSettings.hpp"
#include "game/CGameStateHandler_Render.hpp"
#include "game/SendCommand.hpp"
#include "game/savegame/CSavegame.hpp"
#include "util/Traces.hpp"
#include "util/SAppGlobals.hpp"
#include "engine/IGuiEngine.hpp"
#include "util/Ftol.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/roles/IBuildingRole.hpp"
#include "engine/IEventEngine.hpp"
#include "game/ai/CAIMain.hpp"
#include "game/net/CGameHost.hpp"
#include "game/CGameType.hpp"
#include "game/CGameClock.hpp"
#include "game/cheats/ChatCheats.hpp"
#include "game/net/CNetGame.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "game/states/PanelSetting.hpp"
#include "game/states/SGameOptions.hpp"
#include "game/states/CStateGame.hpp"
#include "CLogicRingBuffer.hpp"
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
#include "CRandomMaps.hpp"
#include "BBSupportImports.h"
#include "msvc6_crt.h"
#include "msvc6/LengthError.hpp"
#include "game/CPlayTimeReminder.hpp"
#include "game/script/ScriptNumberCommands.hpp"
#include "engine/gfxengine/opengl/VirtualScreen.hpp"
#include "engine/GuiDialog.hpp"
#include "util/Log.hpp"
#include "util/BoundedText.hpp"

using engine::gfxengine::opengl::VirtualScreen;

using game::simulation::ObjectFlags;

static_assert(EVENT_GAME_RESULT == (unsigned)::game::states::game::GameEventType::GameResult,
              "EVENT_GAME_RESULT (CStateGame.hpp) and GameEventType::GameResult must match");

using game::simulation::CObjectList;

using ::game::simulation::CBuilding;
using engine::CEvn_Event;
using engine::CEvn_Logic;
using ::game::net::CGameHost;
using ::game::CGameType;
using ::game::cheats::ChatCheats;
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

/* original functions still called */


static CGameHost *NetSession() { return ::game::net::CNetGame::Current()->host; }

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
    if (self->Field70() == 5 || self->Flag54())
        return;
    self->ResultTeam() = ev->wParam;
    self->Flag54()     = 1;
    if (self->gameType.IsType4())
        return;
    engine::IGuiEngine::Current()->SelectControl(engine::GuiDialog::Dialog00, 0x263, true);
    engine::IGuiEngine::Current()->SelectControl(engine::GuiDialog::Dialog08, 0x3A2, true);
    unsigned color = ::game::CPlayerManager::Info(::game::CPlayerManager::LocalPlayer()).colour;
    if ((unsigned)::game::CPlayerManager::Team(::game::CPlayerManager::LocalPlayer()) == ev->wParam) {
        ::game::map::CFogging::Current()->SetLifted(::game::map::CFogging::FogLift::On);
        S4R_SendCommand(engine::EvnEventType::kShowNotice, 1);
        unsigned text = ev->lParam;
        CTextMsgHandler::ShowMessage(text ? (int)(text & 0xFFFF) : 0x8CF, color, 1);
    } else {
        if (self->SendSync())
            ::game::map::CFogging::Current()->SetLifted(::game::map::CFogging::FogLift::On);
        S4R_SendCommand(engine::EvnEventType::kShowNotice, 0);
        unsigned text = ev->lParam;
        CTextMsgHandler::ShowMessage(text ? (int)(text >> 16) : 0x78E, color, 1);
    }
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
                role->CallSwitchProduction();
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
    msvc6::MsvcWString::Concatenate(&prefixed, L"(AI) ", &pl.name);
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
/* 0x12: zoom; lParam = new zoom step. The view position is scaled with the zoom. The original's x87 code (the steps below
   round as it does):
     fild qword [lParam]; fmul qword [-38010.88]; call _ftol
     fild qword [zoom]; fidiv [zoom step]; fild [x]; fmul st, st(1); call _ftol; the same for y */
static void OnZoom(CStateGame *self, const CEvn_Event *ev)
{
    static const double kZoomFactor = -0x1.28f5c28f5c28fp+15; /* -38010.88 */
    const uint32_t v    = static_cast<uint32_t>(ev->lParam);
    const int      step = util::TruncateToInt(static_cast<float>(static_cast<double>(v) * kZoomFactor));
    const int      zoom = 0xE0000 - step;
    /* ratio = zoom / old zoom; the view position x and y *= ratio */
    const float ratio = static_cast<float>(static_cast<double>(static_cast<uint32_t>(zoom)) / static_cast<double>(self->Zoom()));
    const int   x     = util::TruncateToInt(static_cast<float>(static_cast<double>(self->ViewX()) * ratio));
    const int   y     = util::TruncateToInt(static_cast<float>(static_cast<double>(self->ViewY()) * ratio));
    self->ViewX() = x;
    self->ViewY() = y;
    self->Zoom() = zoom;
    self->UpdateView();
}

/* the selection frame being dragged (screen coordinates), all zero when there is none */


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
    if (self->NoTicks())
        return;
    self->LeftButtonDown() = 1;
    if (self->RightButtonDown()) {
        /* right button held too: scroll mode with a fixed cursor in the screen centre */
        if (self->RightDragScrolling()) {
            engine::IGfxEngine::Current()->FixCursor(false, false);
            ev->lParam = self->RightPressY() << 16 | self->RightPressX();
            VirtualScreen::ClientToScreen(util::SAppGlobals::MainWindow(), (POINT *)&self->RightPressX());
            VirtualScreen::SetCursorPos(self->RightPressX(), self->RightPressY());
            self->RightDragScrolling() = 0;
        }
        engine::IGfxEngine::Current()->FixCursor(true, true);
        self->LeftPressX() = ev->lParam & 0xFFFF;
        self->LeftPressY() = ev->lParam >> 16;
        self->ScrollCentreX() = engine::IGfxEngine::Current()->GetOutputWidth() / 2;
        self->ScrollCentreY() = engine::IGfxEngine::Current()->GetOutputHeight() / 2;
        VirtualScreen::ClientToScreen(util::SAppGlobals::MainWindow(), (POINT *)&self->ScrollCentreX());
        VirtualScreen::SetCursorPos(self->ScrollCentreX(), self->ScrollCentreY());
        self->CentreScrolling() = 1;
        return;
    }
    int pt[2] = {(int)(ev->lParam & 0xFFFF), (int)(ev->lParam >> 16)}, map[2];
    if (CStateGame::ScreenToMinimap(pt, map)) {
        /* click on the minimap: centre the view there */
        if (self->GuiInputEnabled())
            GuiInput(self, false);
        int scale     = self->Zoom() >> 16;
        self->MinimapDragging() = 1;
        self->ViewX()  = (int)((unsigned)(scale * map[0] * self->MapSize28()) / 160);
        self->ViewY()  = (int)((unsigned)(scale * map[1] * self->MapSize28()) / 160);
        self->ViewX() -= self->ViewY() / 2;
        self->ViewY() /= 2;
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
    VirtualScreen::ClientToScreen(util::SAppGlobals::MainWindow(), (POINT *)&self->LeftPressX());
    VirtualScreen::SetCursorPos(self->LeftPressX(), self->LeftPressY());
    ReleaseCapture();
}

/* 0x08: left button up; wParam = key flags (8 = ctrl), lParam = y << 16 | x */
static void OnLeftUp(CStateGame *self, const CEvn_Event *ev)
{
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
    if (x < self->ViewRect()[0])
        x = self->ViewRect()[0];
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
    int   x = (int)(ev->lParam & 0xFFFF), y = (int)(ev->lParam >> 16);
    if ((int16_t)y < 0)
        y = 0;
    if ((int16_t)x < 0)
        x = 0;
    self->MouseX() = x;
    self->MouseY() = y;
    if (self->MinimapDragging()) {
        /* dragging on the minimap */
        int pt[2] = {x, y}, map[2];
        CStateGame::ScreenToMinimap(pt, map);
        return;
    }
    if (self->CentreScrolling()) {
        /* both buttons: vertical movement zooms, the cursor stays in the centre */
        POINT p = {0, y};
        VirtualScreen::ClientToScreen(util::SAppGlobals::MainWindow(), &p);
        int d = p.y - self->ScrollCentreY();
        if (d > 0) {
            self->ZoomDown(d / 4);
            VirtualScreen::SetCursorPos(self->ScrollCentreX(), self->ScrollCentreY());
        }
        if (d < 0) {
            self->ZoomUp(-(d / 4));
            VirtualScreen::SetCursorPos(self->ScrollCentreX(), self->ScrollCentreY());
        }
        return;
    }
    if (self->LeftButtonDown()) {
        /* left button held: the selection frame */
        if (Within4(x, self->LeftPressX()) && Within4(y, self->LeftPressY()))
            return;
        if (x < self->ViewRect()[0])
            x = self->ViewRect()[0];
        CStateGame::SelRect().left   = self->LeftPressX();
        CStateGame::SelRect().bottom = y;
        CStateGame::SelRect().top    = self->LeftPressY();
        CStateGame::SelRect().right  = x;
        if (engine::IGfxEngine::Current()->GetCursorShape() != engine::CursorShape::PlaceBuilding && engine::IGfxEngine::Current()->GetCursorShape() != engine::CursorShape::TradeDestination &&
            engine::IGfxEngine::Current()->GetCursorShape() != engine::CursorShape::Waypoint && engine::IGfxEngine::Current()->GetCursorShape() != engine::CursorShape::Hourglass)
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
            VirtualScreen::GetCursorPos(&p);
            VirtualScreen::ScreenToClient(util::SAppGlobals::MainWindow(), &p);
            self->RightPressX() = p.x;
            self->RightPressY() = p.y;
            self->ScrollCentreX() = engine::IGfxEngine::Current()->GetOutputWidth() / 2;
            self->ScrollCentreY() = engine::IGfxEngine::Current()->GetOutputHeight() / 2;
            p.x          = self->ScrollCentreX();
            p.y          = self->ScrollCentreY();
            VirtualScreen::ClientToScreen(util::SAppGlobals::MainWindow(), &p);
            VirtualScreen::SetCursorPos(p.x, p.y);
            return;
        }
        int dx = x - self->ScrollCentreX(), dy = y - self->ScrollCentreY();
        int w = engine::IGfxEngine::Current()->GetOutputWidth(), h = engine::IGfxEngine::Current()->GetOutputHeight();
        if (x > w || y > h) {
            /* bug of the original kept: the centre is given in client coordinates without
               ClientToScreen, so in a window the cursor lands off the window centre */
            VirtualScreen::SetCursorPos(w / 2, h / 2);
            return;
        }
        self->ViewX() += dx;
        self->ViewY() += dy;
        self->UpdateView();
        if (x != self->ScrollCentreX() || y != self->ScrollCentreY()) {
            POINT p = {self->ScrollCentreX(), self->ScrollCentreY()};
            VirtualScreen::ClientToScreen(util::SAppGlobals::MainWindow(), &p);
            VirtualScreen::SetCursorPos(p.x, p.y);
        }
        return;
    }
    /* no button: the scroll direction at the screen border */
    self->BorderScrollX() = 0;
    self->BorderScrollY() = 0;
    if (x == 0)
        self->BorderScrollX() = 1;
    else if (x == self->ViewRect()[2] - 1)
        self->BorderScrollX() = 2;
    if (y == 0)
        self->BorderScrollY() = 3;
    else if (y == self->ViewRect()[3] - 1)
        self->BorderScrollY() = 4;
}

/* 0x09: right button down; returns false when the click went to the minimap */
static bool OnRightDown(CStateGame *self, const CEvn_Event *ev)
{
    if (self->NoTicks())
        return true;
    int pt[2] = {(int)(ev->lParam & 0xFFFF), (int)(ev->lParam >> 16)}, map[2];
    if (CStateGame::ScreenToMinimap(pt, map)) {
        /* order to the minimap position */
        int scale = self->Zoom() >> 16, k = self->MapSize28() * scale;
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
        VirtualScreen::ClientToScreen(util::SAppGlobals::MainWindow(), (POINT *)&self->ScrollCentreX());
        VirtualScreen::SetCursorPos(self->ScrollCentreX(), self->ScrollCentreY());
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
    /* the original zooms about a fixed screen point; here about the cursor, as of the last mouse move */
    self->ZoomAt(delta / 120 * 5, self->MouseX(), self->MouseY());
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
        VirtualScreen::ClientToScreen(util::SAppGlobals::MainWindow(), (POINT *)&self->RightPressX());
        VirtualScreen::SetCursorPos(self->RightPressX(), self->RightPressY());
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
    engine::CursorShape shape = engine::IGfxEngine::Current()->GetCursorShape();
    engine::IGfxEngine::Current()->SetCursorShape(true, engine::CursorShape::Hourglass);
    S4R_BuildSaveList(::game::CGameSettings::Current()->m_gameMode, ::game::CGameSettings::Current()->m_campaign, 0);
    engine::IGfxEngine::Current()->SetCursorShape(true, shape);
    S4R_SendCommand(engine::EvnEventType::kPanelRefresh, 0, reinterpret_cast<uintptr_t>(&game::states::menus::SaveListGlobals::Instance()));
}

/* the game session sends a CEvn_Logic to the players in the mask (bit n = player n + 1) */

/* panel commands 0x26b (open) / 0x26c (refresh) with a pointer to the panel's data in this object */
static void PanelMessage(unsigned type, const void *data) { S4R_SendCommand(type, 0, (unsigned)(uintptr_t)data); }

/* 0x1F: a setting of the panel at +0xe4 changed; wParam = which, lParam = value */
static void OnPanelSetting(CStateGame *self, const CEvn_Event *ev)
{
    using ::game::states::game::PanelSetting;
    using ::game::states::game::SGameOptions;
    SGameOptions *o = self->Options();
    switch (static_cast<PanelSetting>(ev->wParam)) {
    case PanelSetting::TextureQuality:
        o->textureQuality = ev->lParam;
        break;
    case PanelSetting::LandscapeHardware:
        o->landscapeHardware = ev->lParam;
        if (ev->lParam != 0)
            o->textureQuality = 0;
        break;
    case PanelSetting::ObjectHardware:
        o->objectHardware = ev->lParam;
        break;
    case PanelSetting::TextureFiltering:
        o->textureFiltering = ev->lParam;
        break;
    case PanelSetting::ScreenMode:
        if (!S4R_CheckGfxMode(static_cast<engine::ScreenMode::Id>(ev->lParam))) {
            self->FillOptions();
            PanelMessage(engine::EvnEventType::kPanelOpen, self->Options());
            return;
        }
        o->screenMode = static_cast<engine::ScreenMode::Id>(ev->lParam);
        break;
    }
    self->ApplyOptions();
    S4R_SendCommand(0x11);
    self->FillOptions();
    PanelMessage(engine::EvnEventType::kPanelOpen, self->Options());
}


/* 0x24: choose the chat recipients; wParam 1 = own team, 2 = enemies, else everybody human */
static void OnChatRecipients(CStateGame *self, const CEvn_Event *ev)
{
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
    PanelMessage(engine::EvnEventType::kPanelOpen, &self->Options()->f148);
}

/* takes the std::string by value and destroys it */
static void SendChat(const MsvcString *text)
{
    /* bug of the original fixed: its strcpy into the buffer had no bound */
    char buf[0x764];
    util::BoundedCopy::Chars(buf, text->CStr(), sizeof buf);
    unsigned   len = (unsigned)strlen(buf) + 1;
    CEvn_Logic ev(0xFA5, 0, (uint8_t)::game::CPlayerManager::LocalPlayer());
    ev.logic18 = (unsigned)(uintptr_t)buf;
    ev.logic1c = (uint16_t)len;
    CNetGame::Current()->SendTo(&ev, (uint8_t)(1 << (::game::CPlayerManager::LocalPlayer() - 1) | CStateGame::ChatMask()));
}

/* 0x26: a line typed into the chat; wParam = std::string *. Lines starting with '!' are cheats (game/cheats) */
static void OnChatText(CStateGame *self, const CEvn_Event *ev)
{
    const MsvcString *str = (const MsvcString *)(uintptr_t)ev->wParam;
    if (!str || str->len == 0) {
        /* bug of the original kept: an empty line is sent as chat (its crash on a NULL string is fixed) */
        if (str)
            SendChat(str);
        return;
    }
    const char *text = str->CStr();
    if (!text || text[0] != '!' || !ChatCheats::HandleLine(*self, *str))
        SendChat(str);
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
static void SendGoHome() { S4R_SendCommand(0x13, (unsigned)::game::CPlayerManager::Info(::game::CPlayerManager::LocalPlayer()).homeCellY, (unsigned)::game::CPlayerManager::Info(::game::CPlayerManager::LocalPlayer()).homeCellX); }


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
static bool SetGfxMode(CStateGame *self, engine::ScreenMode::Id mode)
{
    if (self->LeftButtonDown() || self->RightButtonDown())
        return false;
    if (!S4R_CheckGfxMode(mode) || ::config::CConfigManager::GfxMode() == mode)
        return true;
    ::config::CConfigManager::GfxMode() = mode;
    S4R_SaveGameSettings();
    SendHandled(0x11);
    self->FillOptions();
    PanelMessage(engine::EvnEventType::kPanelOpen, self->Options());
    return true;
}

/* 0x0B: key down; wParam = virtual key, lParam = modifier flags (4 = shift, 8 = ctrl) */
static bool OnKeyDown(CStateGame *self, const CEvn_Event *ev)
{
    unsigned key  = ev->wParam;
    int      step = ::config::CConfigManager::ScrollStep();
    switch (key) {
    case VK_PAUSE:
        self->TogglePause();
        return true;
    case VK_F12:
        self->CatchUp() = 1; /* catch up with the session */
        return true;
    case VK_LEFT:
    case VK_RIGHT:
    case VK_UP:
    case VK_DOWN:
        /* six scroll steps */
        for (int i = 0; i < 6; i++) {
            step = ::config::CConfigManager::ScrollStep();
            if (key == VK_LEFT)
                self->ViewX() -= step;
            else if (key == VK_RIGHT)
                self->ViewX() += step;
            else if (key == VK_UP)
                self->ViewY() -= step;
            else
                self->ViewY() += step;
        }
        self->UpdateView();
        return TabOrUnhandled(ev);
    case VK_BACK:
        self->SendOrder(0x19F, (ev->lParam >> 2 & 1) != 0, 0, ::game::CPlayerManager::LocalPlayer(), 0, 0);
        return TabOrUnhandled(ev);
    case VK_DELETE:
        /* with cheats on: ctrl+Delete ends the game */
        if (!self->CheatsActive())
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
        if (::game::CGameSettings::Current() && ::game::CGameSettings::Current()->m_gameMode != 2 && (self->CheatsActive() || key <= VK_NUMPAD3))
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
        if (self->SendSync())
            self->SendFA8() = 1; /* sent by CStateGame::Run with the next tick */
        else
            S4R_SendCommand(0x29, 1);
        return true;
    case VK_F2:
        return SetGfxMode(self, engine::ScreenMode::kMenu800x600);
    case VK_F3:
        return SetGfxMode(self, engine::ScreenMode::k1024x768);
    case VK_F4:
        return SetGfxMode(self, engine::ScreenMode::k1280x1024);
    case '0': case '1': case '2': case '3': case '4':
    case '5': case '6': case '7': case '8': case '9': {
        /* settler groups: ctrl = define, twice within 6 ticks = jump there, else select */
        if (self->FieldD8())
            return false;
        unsigned group = key == '0' ? 10 : key - '0';
        if (ev->lParam & 8) {
            SendLogic(0x1D6, group);
            return true;
        }
        if ((ev->lParam & 0x1C) == 0 && (unsigned)self->FieldCC() == group &&
            self->FieldD0() > NetSession()->Tick() - 6) {
            SendLogic(0x1D9, group);
            return true;
        }
        SendLogic(0x1D8, group, ev->lParam >> 2 & 1);
        self->FieldCC() = (int)group;
        self->FieldD0() = NetSession()->Tick();
        return true;
    }
    }
    return TabOrUnhandled(ev);
}

/* ------------------------------------------------------------------------ */
/* events of the game session                                                */
/* ------------------------------------------------------------------------ */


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
    CTextMsgHandler::ShowText("DESYNC: Game not synchronized anymore!" /* "DESYNC: Game not synchronized anymore!" */, 0, 0, 0, 1);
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
    util::CopyText(buf + n, text, sizeof buf - n);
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
        CNetGame *net = ::game::net::CNetGame::Current();
        bool     local = net->usesNetwork ? net->host->IsLocalAddress(ip) != 0 : ip == 0x0100007F;
        if (local)
            continue;
        MsvcString text;
        (::game::net::CNetGame::Current())->AddressText(&text, (unsigned)::game::CGameSettings::Current()->m_address[i]);
        S4R_Trace("Connectionloss: Removing Player index%i, with ip %s" /* "Connectionloss: Removing Player index%i, with ip %s" */, i, text.CStr());
        text.Free();
        NetSession()->DropPlayer(::game::CGameSettings::Current()->m_address[i]);
    }
}


// Origin (inferred): compiler-generated from ordinary C++: fild qword of the tick, fmul, _ftol, store to the save time (0x4CA01B)
// Float to int: _ftol truncation
/* 0x29 / 0xFA8: save the game; wParam 1 = quick save. Multiplayer quick saves are named after the
   map, single player ones "QuickSave.exe"; other saves use the name in 0x7b65fc */
static void OnSaveGame(CStateGame *self, const CEvn_Event *ev)
{
    /* fild qword [tick]; fmul dword [0.071]; call _ftol */
    const uint32_t tick = static_cast<uint32_t>(::game::CGameClock::Instance().GetTick());
    ::game::CPlayTimeReminder::LastReminder() =
        ::util::TruncateToInt(static_cast<float>(static_cast<double>(tick) * ::game::script::SecondsPerTick()));
    engine::CursorShape shape = engine::IGfxEngine::Current()->GetCursorShape();
    engine::IGfxEngine::Current()->SetCursorShape(true, engine::CursorShape::Hourglass);
    MsvcString name;
    name.InitEmpty();
    if (ev->wParam == 1) {
        if (self->SendSync()) {
            char buf[0x400];
            util::CopyText(buf, ::game::CGameSettings::Current()->m_mapFile.CStr());
            /* bug of the original fixed: for a name shorter than ".MAP" it pointed before buf */
            if (strlen(buf) >= strlen(".MAP"))
                crt_mbsupr((unsigned char *)buf + strlen(buf) - strlen(".MAP"));
            if (unsigned char *ext = crt_mbsstr((unsigned char *)buf, (const unsigned char *)".MAP"))
                *ext = 0;
            MsvcString path;
            path.InitEmpty();
            path.Assign(buf);
            /* the file-name object of the end statistic (Obj65D6D0) */
            CRandomMaps *const fileNames = static_cast<CRandomMaps *>(::game::states::menus::CStateEndStatistic::Obj65D6D0());
            fileNames->CallResolveMapName(&path);
            util::CopyText(buf, path.CStr());
            /* the part after the last '\' */
            const char *file = buf;
            if (unsigned char *p = crt_mbsstr((unsigned char *)buf, (const unsigned char *)"\\")) {
                for (;;) {
                    p++;
                    if (*p == 0) {
                        file = buf;
                        break;
                    }
                    file = (const char *)p;
                    p    = crt_mbsstr(p, (const unsigned char *)"\\");
                    if (!p)
                        break;
                }
            }
            name.Assign(file);
            /* name += ".exe", as VC6 inlines it */
            const char *exe = ".exe";
            unsigned    add = (unsigned)strlen(exe);
            if (msvc6::MsvcString::npos - name.len <= add)
                msvc6::ThrowLengthError();
            if (add) {
                unsigned len = name.len + add;
                if (name.Grow(len, false)) {
                    memcpy(name.ptr + name.len, exe, add);
                    name.Eos(len);
                }
            }
            path.Free();
        } else {
            name.Assign("QuickSave.exe" /* "QuickSave.exe" */);
        }
    } else {
        MsvcString full;
        msvc6::MsvcString::Concatenate(&full, &game::states::menus::SaveListGlobals::Instance().saveName, ".exe" /* ".exe" */);
        name.Assign(full);
        full.Free();
    }
    engine::IGuiEngine::Current()->SelectControl(engine::GuiDialog::Dialog00, 0x263, true);
    engine::IGuiEngine::Current()->SelectControl(engine::GuiDialog::Dialog08, 0x3A0, true);
    S4R_Trace("StateGameII: Saving %s" /* "StateGameII: Saving %s" */, name.CStr());
    if (!S4R_WriteSave(&name)) {
        CTextMsgHandler::ShowMessage(0x9E4, 0, 1);
    } else {
        self->Tick0xDC() = ::game::CGameType::Current()->tick;
        CTextMsgHandler::ShowMessage(0x7A5, 0, 1);
    }
    S4R_BuildSaveList(::game::CGameSettings::Current()->m_gameMode, ::game::CGameSettings::Current()->m_campaign, 0);
    S4R_SendCommand(engine::EvnEventType::kPanelOpen, 0, reinterpret_cast<uintptr_t>(&game::states::menus::SaveListGlobals::Instance()));
    engine::IGfxEngine::Current()->SetCursorShape(true, shape);
    self->NextFrameTime() = (int)timeGetTime() + 0x47;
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


/* the event types of the logic go into the ring at +0xb0 (PutTailEntry, its slot 1) */
static void ToGuiController(CStateGame *self, const CEvn_Event *ev, unsigned line, const char *msg)
{
    if (!self->LogicRing()->PutTailEntry(ev) &&
        BBSupportDbgReport(1, "Main\\States\\StateGameII.cpp" /* source file of StateGameII.cpp */, line, msg) == 1)
        __debugbreak();
}

/* most cases are handled (true); false lets the state handler pass the event on */
bool CStateGame::HandleEvent(const CEvn_Event *cev)
{
    /* some cases change the event they get (as the original does) */
    CEvn_Event *ev = const_cast<CEvn_Event *>(cev);
    unsigned    type = ev->type;
    if (type > 0x190 && type < 0x1E9) {
        ToGuiController(this, ev, 0x113, "Internal error (L1)- aborting!\nInterner Fehler (L1) aufgetreten! Programm wird abgebrochen!" /* "Internal error (L1)- aborting! ..." */);
        return true;
    }
    if (type > 0x1388 && type < 0x13BD) {
        ToGuiController(this, ev, 0x12C, "Internal error (L2)- aborting!\nInterner Fehler (L2) aufgetreten! Programm wird abgebrochen!" /* "Internal error (L2)- aborting! ..." */);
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
        PanelMessage(engine::EvnEventType::kPanelRefresh, Options());
        return true;
    case GameEventType::PanelButton1B: PanelMessage(engine::EvnEventType::kPanelRefresh, &Options()->f110); return true;
    case GameEventType::PanelButton1C: PanelMessage(engine::EvnEventType::kPanelRefresh, &Options()->f128); return true;
    case GameEventType::PanelButton1D: PanelMessage(engine::EvnEventType::kPanelRefresh, &Options()->f13c); return true;
    case GameEventType::PanelButton1E: PanelMessage(engine::EvnEventType::kPanelRefresh, &Options()->f148); return true;
    case GameEventType::PanelSetting: OnPanelSetting(this, ev); return true;
    case GameEventType::ApplyAllOptions:
        ApplyOptions();
        ApplySoundOptions();
        return true;
    case GameEventType::ApplyOptions: ApplyOptions(); return true;
    case GameEventType::ApplyOptionsMsgs:
        ApplyOptions();
        CTextMsgHandler::SetMaxMessages(Options()->msgHistory);
        CTextMsgHandler::PurgeUnclassified();
        return true;
    case GameEventType::ApplyOptionsFill:
        ApplyOptions();
        FillOptions();
        PanelMessage(engine::EvnEventType::kPanelOpen, &Options()->f148);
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
        NetSession()->DropPlayer(::game::CPlayerManager::Info(((CEvn_Logic *)ev)->player).netAddress);
        return true;
    case GameEventType::SessionRandomSync:
        if (BothActive(ev))
            CheckSync((unsigned *)&Field10(), ev, &CStateGame::DesyncTimeRandom(),
                      "DESYNC: Game not synchronized anymore (random check failed)!" /* "DESYNC: ... (random check failed)!" */);
        return true;
    case GameEventType::ChatReceived: OnChatReceived(ev); return true;
    case GameEventType::SessionUpdateSync:
        if (BothActive(ev) && SendSync())
            CheckSync((unsigned *)&Field18(), ev, &CStateGame::DesyncTimeUpdate(),
                      "DESYNC: Game not synchronized anymore (update check failed)!" /* "DESYNC: ... (update check failed)!" */);
        return true;
    case GameEventType::SessionTimeAdjust:
        /* the session moves the frame time */
        /* fix of a bug of the original: on a host the adjustment can arrive before the first timed frame, while the time is
           still 0; Run then never starts it and the ticks run back to back once no player holds them */
        if (NextFrameTime() == 0)
            NextFrameTime() = timeGetTime();
        NextFrameTime() += ev->wParam;
        S4R_Trace("StateGame: Time adjusted from network! %d" /* "StateGame: Time adjusted from network! %d" */, ev->wParam);
        return true;
    case GameEventType::SessionSaveGame: OnSaveGame(this, ev); return true;
    case GameEventType::SessionPlayerAddress: OnPlayerAddress(ev); return true;
    }
    return false;
}

bool CC_THISCALL S4R_CStateGame_HandleEvent(CStateGame *self, const CEvn_Event *ev) { return self->CStateGame::HandleEvent(ev); }
