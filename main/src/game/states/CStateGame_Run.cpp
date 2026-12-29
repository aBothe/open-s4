/**
 * @file CStateGame_Run.cpp
 * @brief CGameStateHandler, CStateGame: the running game's loop and leaving a game
 * @details
 *   Leaving a game through "Extras" -> "Quit" -> "Yes": the in-game "Extras" dialog (0x56F1D0) and the quit
 *   confirmation (0x564390). CStateGame's per-frame loop (Run, 0x4C54A0: frame timing, rendering, game ticks, catching
 *   up, random-seed sync). Its game end (0x4C5B90) queues the statistics and the menu to return to.
 */

/*
 * CStateGame_Run.cpp - leaving a running game through "Extras" -> "Quit" -> "Yes"
 *
 *   0x56F1D0  "Extras" dialog of the in-game GUI (dialog 8 of the game's GUI set, not of the start screens)
 *   0x564390  quit confirmation (dialog 0x22); "Yes" sends event 0x17 to the current state
 *   0x4C5B90  CStateGame: end of the game, queues the statistics and the menu to return to
 *
 * The rest of CStateGame (0x4C4850) stays original: its HandleEvent (0x4C75F0) sets the end flag
 * (this+0xDB) on event 0x17, and its Run (0x4C54A0) calls the end function in the next game tick.
 * The "Extras" button of the in-game toolbar (0x563F2D, inside a larger original function) opens 0x56F1D0.
 */
#include "s4.h"
#include "game/states/StateFactories.hpp"
#include "CGuiEventHandler.hpp"
#include "game/misc/CPerformanceDisplay.hpp"
#include "game/states/CStateBriefing.hpp"
#include "engine/IGuiEngine.hpp"
#include "resources/CTextManager.hpp"
#include "engine/IGfxEngine.hpp"
#include "game/CEndStatistic.hpp"
#include "engine/IEventEngine.hpp"
#include "game/net/CGameHost.hpp"
#include "game/net/CNetGame.hpp"
#include "game/CGameStateHandler.hpp"
#include "game/CGameType.hpp"
#include "game/CGameClock.hpp"
#include "game/simulation/CMapObjectMgr.hpp"
#include "game/states/CStateGame.hpp"
#include "game/statistics/CStatistic.hpp"
#include "game/statistics/StatisticSnapshot.hpp"
#include "game/CTextMsgHandler.hpp"
#include "game/states/CStateEcoStatistic.hpp"
#include "game/states/CStateAOSplash.hpp"
#include "game/states/CStateVictoryScreen.hpp"
#include "game/states/campaigns/CStateCampaign3X3.hpp"
#include "game/CPlayerManager.hpp"
#include "util/SAppGlobals.hpp"
#include "config/CConfigManager.hpp"
#include "game/states/CStateEndStatistic.hpp"
#include "game/states/CStateMainMenu.hpp"
#include "game/states/CStateVideo.hpp"
#include "game/GuiTooltips.hpp"
#include "game/net/CMessageStacks.hpp"
#include "game/net/NetLog.hpp"

using ::game::CEndStatistic;
using engine::CEvn_Event;
using engine::CEvn_Logic;
using ::game::net::CGameHost;
using ::game::CGameStateHandler;
using ::game::CGameType;
using ::game::states::game::CStateGame;
using ::game::statistics::CStatistic;
using ::game::CTextMsgHandler;
using msvc6::MsvcString;

#define DLG_EXTRAS 8    /* in the game's GUI set */
#define DLG_QUIT   0x22
#define DLG_GOALS  0x23 /* opened by the second Extras button; its procedure 0x554720 is original */

/* commands sent by these dialogs (CEvn_Event::type); 0x17 is handled by CStateGame::HandleEvent */
#define CMD_EXTRAS_CLOSE   0x192 /* sent first by every Extras button */
#define CMD_EXTRAS_0x3A0   0x28
#define CMD_EXTRAS_GOALS   0x1B4 /* the second button in an economy game, instead of dialog 0x23 */
#define CMD_EXTRAS_0x3A3   0x1E
#define CMD_QUIT_GAME      0x17
#define CMD_QUIT_NO_1      engine::EvnEventType::kSelectionCleared
#define CMD_QUIT_NO_2      engine::EvnEventType::kOpenMenu
#define CMD_GAME_ENDED     0xFA2 /* sent to the game session by OnGameEnd */

/* ------------------------------------------------------------------------ */
/* game data used here                                                       */
/* ------------------------------------------------------------------------ */
/* the in-game GUI object (CGuiEventHandler::Current): panelDialog (+0x1c) = the open pop-up dialog, -1 for none */
#define IngamePopup()           (CGuiEventHandler::Current()->panelDialog)


#define STATE_ECO_STATISTIC     (&::game::states::menus::CStateEcoStatistic::Create) /* CStateEcoStatistic (0x4C3780) */
#define STATE_0x4C06A0          (&::game::states::addons::CStateAOSplash::Create) /* 0x4C06A0: param = mission; after campaigns 12 and 15 */
#define STATE_0x4DD7F0          (&::game::states::menus::CStateVictoryScreen::Create) /* 0x4DD7F0: param = campaign 1..3, after its third mission */



static void SetTooltip(int param) { engine::IGuiEngine::Current()->SetTooltip(param == -1 ? engine::IGuiEngine::EmptyText() : resources::CTextManager::Current()->GetText(param)); }
static void SetTooltipExt(int param) { engine::IGuiEngine::Current()->SetTooltipExt(param == -1 ? engine::IGuiEngine::EmptyText() : resources::CTextManager::Current()->GetText(param)); }

static void SendLogic(unsigned type)
{
    CEvn_Logic ev(type);
    engine::IEventEngine::Current()->SendAMessage(ev);
}

/* close the open pop-up dialog of the in-game GUI and open `dialog` in its place */
static void OpenPopup(int dialog, GuiDialogProc proc)
{
    if (IngamePopup() != -1) {
        engine::IGuiEngine::Current()->CloseDialog(IngamePopup());
        IngamePopup() = -1;
    }
    engine::IGuiEngine::Current()->OpenDialog(dialog, proc);
    IngamePopup() = dialog;
}

/* ------------------------------------------------------------------------ */
/* 0x56F1D0 - "Extras" (dialog 8)                                            */
/* ------------------------------------------------------------------------ */

bool CC_CDECL S4R_ExtrasDialogProc(int event, int ctrl, int param)
{
    if (!engine::IEventEngine::Current())
        return false;
    switch (event) {
    case GUI_EVENT_OPEN:
        engine::IGuiEngine::Current()->SelectControl(DLG_EXTRAS, 0x3A0, true);
        CStateGame::ExtrasEconomyGame() = *(int *)(reinterpret_cast<char *>(::game::CGameType::Current()) + 0x50) == 3;
        /* the mission goals button: only with a briefing text, or in an economy game */
        if (!MSVCP60_NeCStr(&::game::states::campaigns::CStateBriefing::SubtitleText(), engine::IGuiEngine::EmptyText()) && !CStateGame::ExtrasEconomyGame())
            engine::IGuiEngine::Current()->EnableControl(DLG_EXTRAS, 0x3A1, false);
        else
            engine::IGuiEngine::Current()->EnableControl(DLG_EXTRAS, 0x3A1, true);
        break;
    case GUI_EVENT_HOVER:       S4R_GuiSound(ctrl & 0x10000 ? 1 : 0); break;
    case GUI_EVENT_TOOLTIP:     SetTooltip(param); break;
    case GUI_EVENT_TOOLTIP_EXT: SetTooltipExt(param); break;
    case GUI_EVENT_CLICK:
        switch (ctrl & 0xFFFF) {
        case 0x3A0: {
            S4R_GuiSound(2);
            CEvn_Logic close(0); /* built with the imported constructor here, inline everywhere else */
            CEvn_Logic::FromImport(&close, CMD_EXTRAS_CLOSE, 0, 0);
            engine::IEventEngine::Current()->SendAMessage(close);
            SendLogic(CMD_EXTRAS_0x3A0);
            break;
        }
        case 0x3A1:
            S4R_GuiSound(2);
            SendLogic(CMD_EXTRAS_CLOSE);
            if (CStateGame::ExtrasEconomyGame())
                SendLogic(CMD_EXTRAS_GOALS);
            else if (CGuiEventHandler::Current())
                OpenPopup(DLG_GOALS, S4R_DialogProc_554720);
            break;
        case 0x3A2: /* "Quit" */
            S4R_GuiSound(2);
            SendLogic(CMD_EXTRAS_CLOSE);
            if (CGuiEventHandler::Current())
                OpenPopup(DLG_QUIT, S4R_QuitDialogProc);
            S4R_Log("extras: quit");
            break;
        case 0x3A3:
            S4R_GuiSound(2);
            SendLogic(CMD_EXTRAS_CLOSE);
            SendLogic(CMD_EXTRAS_0x3A3);
            break;
        }
        break;
    }
    return true;
}

/* ------------------------------------------------------------------------ */
/* 0x564390 - quit confirmation (dialog 0x22)                                */
/* ------------------------------------------------------------------------ */

void CC_CDECL S4R_InitQuitDialog()
{
    if (resources::CTextManager::Current())
        engine::IGuiEngine::Current()->SetText(DLG_QUIT, 0x42E, resources::CTextManager::Current()->GetText(0x7BF));
}

bool CC_CDECL S4R_QuitDialogProc(int event, int ctrl, int param)
{
    if (!engine::IEventEngine::Current())
        return false;
    switch (event) {
    case GUI_EVENT_OPEN:        S4R_InitQuitDialog(); break;
    case GUI_EVENT_HOVER:       S4R_GuiSound(ctrl & 0x10000 ? 1 : 0); break;
    case GUI_EVENT_TOOLTIP:     SetTooltip(param); break;
    case GUI_EVENT_TOOLTIP_EXT: SetTooltipExt(param); break;
    case GUI_EVENT_CLICK:
        switch (ctrl & 0xFFFF) {
        case 0x42F: /* "Yes" */
            S4R_GuiSound(2);
            S4R_Log("quit confirmed");
            S4R_SendCommand(CMD_QUIT_GAME);
            break;
        case 0x430: /* "No" */
            S4R_GuiSound(2);
            S4R_SendCommand(CMD_QUIT_NO_1);
            S4R_SendCommand(CMD_QUIT_NO_2);
            break;
        }
        break;
    }
    return true;
}

/* ------------------------------------------------------------------------ */
/* 0x4C5B90 - CStateGame: the game has ended                                 */
/* ------------------------------------------------------------------------ */

/* the main menu sub-menu to return to after a game of campaign `c` (CStateMainMenu parameter);
   index c - 1 for c = 1..24, from the two tables at 0x4C60C4 / 0x4C608C */
static const uint8_t kReturnMenu[24] = {
    2, 2, 2,          /* 1-3: Romans, Vikings, Mayas -> CStateCampaign3X3 */
    1,                /* 4: Dark Tribe */
    6, 8, 7, 9, 9,    /* 5-9: Mission CD */
    0,                /* 10 */
    11, 13, 12, 15, 14, /* 11-15: Add-On */
    0,                /* 16 */
    16, 16, 16, 16,   /* 17-20: Mission CD 2 ("New World") */
    17, 17, 17, 17,   /* 21-24: Mission CD 3 */
};

void CStateGame::OnGameEnd()
{
    /* keep the statistics of this game */
    CEndStatistic::Instance().MarkGameEnd();
    {
        /* the copy of the statistics without the vptr (the players and the tail; Store reads nothing else) */
        ::game::statistics::StatisticSnapshot copy;
        memcpy(copy.bytes + sizeof(void *), reinterpret_cast<const char *>(&::game::statistics::CStatistic::Instance()) + sizeof(void *),
               sizeof(::game::statistics::CStatistic) - sizeof(void *));
        CEndStatistic::Instance().Store(copy);
    }
    if (!CGameType::Current()->IsType4())
        CGameStateHandler::PushState(*(int *)(reinterpret_cast<char *>(::game::CGameType::Current()) + 0x50) == 3 ? STATE_ECO_STATISTIC : &::game::states::menus::CStateEndStatistic::Create, 0);

    CEvn_Logic ended(0);
    CEvn_Logic::FromImport(&ended, CMD_GAME_ENDED, 0, (uint8_t)::game::CPlayerManager::LocalPlayer());
    ::game::net::CNetGame::Current()->Send(&ended);
    EndRequested() = 0;
    char *net = (char *)::game::net::CNetGame::Current();
    (*reinterpret_cast<::game::net::CGameHost **>(net + 8))->FlushEventQueue();
    net[6] = 0;

    bool won = ResultTeam() == ::game::CPlayerManager::Team(::game::CPlayerManager::LocalPlayer());
    int  menu;
    if (((CGameType *)Session20())->IsType4()) {
        menu = 3;
    } else if (::game::CGameSettings::Current()->m_gameMode != 3) { /* not a campaign game */
        menu = 0;
    } else {
        int mission = ::game::CGameSettings::Current()->m_mission; /* 0-based */
        if (won && S4R_GetCampaignProgress(::game::CGameSettings::Current()->m_campaign) < mission + 1)
            ::game::states::campaigns::CStateCampaign3X3::SetCampaignProgress(::game::CGameSettings::Current()->m_campaign, mission + 1);

        int campaign = ::game::CGameSettings::Current()->m_campaign;
        if (campaign == 4 && won && ::game::CGameSettings::Current()->m_mission == 11) {
            /* the Dark Tribe campaign won: closing video */
            if (::config::CConfigManager::PlayIntro() == 1)
                CGameStateHandler::PushState(&::game::states::menus::CStateVideo::Create, 6);
            menu = 0;
        } else if (campaign == 15 && won) {
            if (::game::CGameSettings::Current()->m_mission == 4 && ::config::CConfigManager::PlayIntro() == 1)
                CGameStateHandler::PushState(&::game::states::menus::CStateVideo::Create, 9);
            if (::game::CGameSettings::Current()->m_mission == 11 && ::config::CConfigManager::PlayIntro() == 1)
                CGameStateHandler::PushStateInlined(&::game::states::menus::CStateVideo::Create, 10);
            switch (::game::CGameSettings::Current()->m_mission) {
            case 1: case 3: case 6: case 8: case 9:
                CGameStateHandler::PushStateInlined(STATE_0x4C06A0, ::game::CGameSettings::Current()->m_mission);
                break;
            }
            menu = 14;
        } else if (campaign == 12 && won) {
            if (::game::CGameSettings::Current()->m_mission == 1)
                CGameStateHandler::PushStateInlined(STATE_0x4C06A0, -1);
            menu = 13;
        } else if (::game::CGameSettings::Current()->m_mission == 2 && won && (campaign == 1 || campaign == 2 || campaign == 3)) {
            /* the last mission of a race won */
            CGameStateHandler::PushStateInlined(STATE_0x4DD7F0, campaign);
            menu = 0;
        } else {
            menu = (unsigned)(campaign - 1) < 24 ? kReturnMenu[campaign - 1] : 0;
        }
    }
    S4R_Log("game ended (won %d), back to main menu %d", won, menu);
    CGameStateHandler::PushStateInlined(&::game::states::menus::CStateMainMenu::Create, menu);
    ::game::CGameStateHandler::StateListChanged() = 1;
}

/* ------------------------------------------------------------------------ */
/* 0x4C54A0 - CStateGame::Run: one frame of the running game                 */
/* ------------------------------------------------------------------------ */

#define CMD_RANDOM_SEED 0xFA3
#define CMD_SYNC_FA6    0xFA6
#define CMD_FA8         0xFA8
#define MAX_CATCH_UP    0x348 /* game ticks in one frame while catching up */

/* the target handle of the event engine, as the inline CEvn_Event constructor reads it */
static unsigned EventTarget()
{
    void **target = engine::IEventEngine::Current()->CurrentHandle();
    return target ? (unsigned)(uintptr_t)*target : 0;
}

/* test switch: the milliseconds per tick from S4REBUILD_TICKMS (0 when unset: the game's own steps) */
static DWORD TestTickMs()
{
    static bool read  = false;
    static DWORD value = 0;
    if (!read) {
        char v[16];
        read = true;
        if (GetEnvironmentVariableA("S4REBUILD_TICKMS", v, sizeof v))
            value = (DWORD)atoi(v);
    }
    return value;
}

/* not part of the original: the mouse or the keyboard was used within the last 200 ms. The world changes only with a game
 * tick, so without input a frame drawn between two ticks would be the same picture again. */
static bool InputRecent()
{
    LASTINPUTINFO last = {sizeof(LASTINPUTINFO), 0};
    return !GetLastInputInfo(&last) || GetTickCount() - last.dwTime < 200;
}

/* not part of the original: a paused picture changes only with input to the game, with a scroll (the mouse resting at a
 * screen edge scrolls without new input) and when the window comes back. After any of these it is drawn for a while, which
 * also covers the frames the renderer needs to set itself up again after the window was minimized. */
static bool PausedRedrawWanted(CStateGame &game)
{
    constexpr DWORD kRedrawMilliseconds = 2000;
    static DWORD changedAt;
    static HWND  lastForeground;
    static BOOL  lastMinimized;
    static int   lastViewX, lastViewY, lastZoom;

    const HWND window     = util::SAppGlobals::MainWindow();
    const HWND foreground = GetForegroundWindow();
    const BOOL minimized  = IsIconic(window);
    const bool changed    = (foreground == window && InputRecent()) || foreground != lastForeground ||
                         minimized != lastMinimized || game.ViewX() != lastViewX || game.ViewY() != lastViewY ||
                         game.Zoom() != lastZoom || ::game::CGameStateHandler::ScreenshotRequested();
    lastForeground = foreground;
    lastMinimized  = minimized;
    lastViewX      = game.ViewX();
    lastViewY      = game.ViewY();
    lastZoom       = game.Zoom();
    if (changed)
        changedAt = GetTickCount();
    return GetTickCount() - changedAt < kRedrawMilliseconds;
}

bool CStateGame::Run()
{
    FrameDrawn()       = 0;
    bool skippedFrame = false; /* on time: the frame of this tick was not rendered */
    if (::game::states::game::CStateGame::GameSpeed() == 0)
        return true;

    DWORD step; /* ms per game tick */
    if (::game::states::game::CStateGame::GameSpeed() == 99) {
        step        = 0x47;
        ::game::states::game::CStateGame::GameSpeed() = 0;
        DrawGame();
        engine::IGfxEngine::Current()->ShowFrame();
    } else if (::game::states::game::CStateGame::GameSpeed() == 1) {
        step = 0x47;
    } else if (::game::states::game::CStateGame::GameSpeed() == 2) {
        step = 0x2F;
    } else {
        step = 0x47u / (unsigned)(::game::states::game::CStateGame::GameSpeed() - 1);
    }
    /* test switch (not part of the original): S4REBUILD_TICKMS=N sets the milliseconds per game tick (the simulation
       counts ticks, so a mission without input gives the same tick trace; see README) */
    if (DWORD test = TestTickMs())
        step = test;
    if (::config::CConfigManager::BorderScroll() && ::config::CConfigManager::Fullscreen())
        BorderScroll();

    if (!Started()) {
        ::game::misc::CPerformanceDisplay::Reset(); /* rebuild only */
        S4R_SendCommand(engine::EvnEventType::kPanelClosed);
        S4R_SendCommand(engine::EvnEventType::kSelectMenuButtons, 7);
        S4R_SendCommand(0x6A, 7);
        CTextMsgHandler::Refresh(0, 1);
        if (Field70() == 3) {
            engine::IGuiEngine::Current()->SelectControl(0, 0x263, true);
            engine::IGuiEngine::Current()->SelectControl(8, 0x3A1, true);
        }
    }
    if (!engine::IEventEngine::Current()->DispatchSystemMessages())
        return false;
    ::game::net::CNetGame::Current()->Pump();

    /* rebuild only: the original keeps drawing the same picture while the game is paused */
    if (NoTicks() && Started() && !PausedRedrawWanted(*this)) {
        constexpr DWORD kPausedWaitMilliseconds = 10;
        NextFrameTime() = 0; /* the next frame starts the pacing anew */
        MsgWaitForMultipleObjectsEx(0, NULL, kPausedWaitMilliseconds, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
        return true;
    }

    if (!Timed()) {
        engine::IGuiEngine::Current()->RenderGui();
        DrawGame();
        engine::IGfxEngine::Current()->ShowFrame();
    } else {
        if (NextFrameTime() == 0)
            NextFrameTime() = timeGetTime();
        int late = (int)(timeGetTime() - NextFrameTime());
        if (::game::CGameStateHandler::ScreenshotRequested()) {
            DrawGame();
            engine::IGfxEngine::Current()->ShowFrame();
        }
        engine::IGuiEngine::Current()->RenderGui();
        RenderHistory() >>= 1;
        if (late < 0) {
            /* ahead of time: draw, and keep drawing until the tick is due (the original always; here only after input) */
            DrawGame();
            RenderHistory() |= 0x80000000;
            bool drawn = true; /* a frame that is not shown yet */
            while (timeGetTime() + RenderTime() < NextFrameTime()) {
                if (drawn)
                    engine::IGfxEngine::Current()->ShowFrame();
                else
                    Sleep(1);
                drawn = false;
                if (!engine::IEventEngine::Current()->DispatchSystemMessages())
                    return false;
                if (InputRecent()) {
                    engine::IGuiEngine::Current()->RenderGui();
                    DrawGame();
                    drawn = true;
                }
            }
            int left = (int)(timeGetTime() - NextFrameTime());
            if (left < 0)
                Sleep((DWORD)-left);
        } else if (RenderHistory() < CStateGame::RenderSkipLimit()) {
            DrawGame();
            RenderHistory() |= 0x80000000;
        } else {
            skippedFrame = true;
        }

        bool caughtUp = false;
        int  ticksRun = 0; /* for the network log */
        if (!NoTicks()) {
            /* the game ticks: one, or up to MAX_CATCH_UP while catching up */
            int   ticks = 0;
            char *net   = (char *)::game::net::CNetGame::Current();
            *(unsigned *)(reinterpret_cast<char *>(::game::states::game::CStateGame::Current()) + 0x24) = ((CGameHost *)*(void **)(net + 8))->Tick();
            if (!engine::IEventEngine::Current()->DispatchSystemMessages())
                return false;
            for (;;) {
                ::game::net::CNetGame::Current()->Pump();
                net = (char *)::game::net::CNetGame::Current();
                if (((CGameHost *)*(void **)(net + 8))->TickReady(false)) {
                    net    = (char *)::game::net::CNetGame::Current();
                    net[6] = ((CGameHost *)*(void **)(net + 8))->TickReady(true);
                    unsigned tick = static_cast<unsigned>(S4R_CGameHost_Tick2(reinterpret_cast<::game::net::CGameHost *>(*(void **)((char *)::game::net::CNetGame::Current() + 8))));
                    ::game::CGameClock::Instance().SetTickValue(tick);
                    CStateGame::CurrentTick() = tick;
                    if (EndRequested()) {
                        OnGameEnd();
                        return true;
                    }
                    if (SendFA8()) {
                        CEvn_Logic ev(0);
                        CEvn_Logic::FromImport(&ev, CMD_FA8, 1, (uint8_t)::game::CPlayerManager::LocalPlayer());
                        ::game::net::CNetGame::Current()->Send(&ev);
                        Tick0xDC() = tick;
                        SendFA8()  = 0;
                    }
                    if (SendSync()) {
                        unsigned low = tick & 0xFF;
                        if (low == 0x80) {
                            /* every 256 ticks: advance the shared random seed and send it */
                            util::CRandom &random = ::game::CGameType::Current()->random;
                            random.Step();
                            if (!(static_cast<unsigned>(::game::net::CMessageStacks::SyncPlayerMask()) & EventTarget())) {
                                CEvn_Logic ev(CMD_RANDOM_SEED, random.seed >> 16, (uint8_t)::game::CPlayerManager::LocalPlayer());
                                ::game::net::CNetGame::Current()->Send(&ev);
                                SeedSyncTick() = static_cast<unsigned>(::game::CGameClock::Instance().GetTick());
                            }
                        }
                        if (low == 0 && !(static_cast<unsigned>(::game::net::CMessageStacks::SyncPlayerMask()) & EventTarget())) {
                            CEvn_Logic ev(CMD_SYNC_FA6, ::game::simulation::CMapObjectMgr::LogicCrc(), (uint8_t)::game::CPlayerManager::LocalPlayer());
                            ::game::net::CNetGame::Current()->Send(&ev);
                        }
                    }
                    S4R_GameRun_Run();
                    net = (char *)::game::net::CNetGame::Current();
                    (*reinterpret_cast<::game::net::CGameHost **>(net + 8))->FlushEventQueue();
                    net[6] = 0;
                    ticks++;
                    ticksRun++;
                }
                if (!CatchUp())
                    break;
                if (ticks >= MAX_CATCH_UP || SendSync()) {
                    /* caught up: show the frame, and time the next tick from now */
                    if (!skippedFrame)
                        engine::IGfxEngine::Current()->ShowFrame();
                    engine::IGfxEngine::Current()->RenderFrame(true, false);
                    CatchUp()       = 0;
                    NextFrameTime() = timeGetTime() + step;
                    caughtUp        = true;
                    break;
                }
                net = (char *)::game::net::CNetGame::Current();
                *(unsigned *)(reinterpret_cast<char *>(::game::states::game::CStateGame::Current()) + 0x24) = ((CGameHost *)*(void **)(net + 8))->Tick();
                if (!engine::IEventEngine::Current()->DispatchSystemMessages())
                    return false;
            }
        }
        {
            const ::game::net::CMessageStacks &stacks = *::game::net::CNetGame::Current()->host->stacks;
            ::game::net::NetLog::Frame(step, late, ticksRun, stacks.Tick2(), stacks.Tick());
        }
        /* quirk of the original kept: after catching up, the frame is shown a second time and
           the next tick time, already set to now + step, gets another step added */
        if (caughtUp || !skippedFrame)
            engine::IGfxEngine::Current()->ShowFrame();
        NextFrameTime() += step;
        Field18() = 0;
        Field10() = 0;
    }
    if (!Started()) {
        ::game::net::CNetGame::Current()->host->SendTickEvent();
        Started() = 1;
    }
    return true;
}

void CC_THISCALL S4R_CStateGame_OnGameEnd(CStateGame *self) { self->OnGameEnd(); }
bool CC_THISCALL S4R_CStateGame_Run(CStateGame *self) { return self->CStateGame::Run(); }
