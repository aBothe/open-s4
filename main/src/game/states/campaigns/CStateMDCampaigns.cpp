/*
 * CStateMDCampaigns.cpp - CStateMDCampaigns, the Mission CD campaigns menu (dialog 0 of the Mission CD start screens)
 */
#include "s4.h"
#include "addons/CMissionCD.hpp"
#include "engine/IGuiEngine.hpp"
#include "engine/IGfxEngine.hpp"
#include "game/states/MenuStateCommon.hpp"
#include "engine/IEventEngine.hpp"
#include "game/states/CGameState.hpp"
#include "game/CGameStateHandler.hpp"
#include "game/states/campaigns/CStateMDCampaigns.hpp"
#include "game/states/campaigns/CStateMDBriefing.hpp"
#include "game/StateList.hpp"

using engine::CEvn_Event;
using ::game::states::CGameState;
using ::game::CGameStateHandler;
using ::game::states::addons::CStateMDCampaigns;

#define MDCampaignsDialogProc   ((GuiDialogProc)0x005462B0) /* original: the Mission CD's campaigns screen */
#define MAIN_SCREEN_PROC        S4R_MainScreenDialogProc /* 0x540420: the main menu's screens (ShowMainScreen) */
#define g_mdRenderInit          GAME_VAR(uint8_t, 0x007B883E) /* bit 0: the last render time is set */
#define g_mdLastRender          GAME_VAR(DWORD, 0x007B8840)
#define g_mdProgress            GAME_VAR(int, 0x007B451C)   /* GetCampaignProgress(10) when the menu opens; meaning not known yet */
#define g_aiLevelSaved          GAME_VAR(int, 0x007B8DF8)   /* the AI level as last written to the config */
#define CMD_MD_MAIN_MENU        0x1B5A /* back to the main menu (Esc sends it too) */
#define CMD_MD_STATE_5B         0x1B5B /* pushes state factory 0x4D99E0 (pushed at the end) */
#define CMD_MD_STATE_5C         0x1B5C /* pushes state factory 0x4D9610 */
#define CMD_MD_STATE_5D         0x1B5D /* pushes state factory 0x4DA750 */
#define CMD_MD_STATE_5E         0x1B5E /* pushes state factory 0x4D7D30 with parameter 10 (inlined push) */
#define CMD_MD_STATE_5F         0x1B5F /* pushes state factory 0x4DA2F0 */
#define MD_FACTORY_4D99E0       ((GameStateFactory)0x004D99E0)
#define MD_FACTORY_4D9610       ((GameStateFactory)0x004D9610)
#define MD_FACTORY_4DA750       ((GameStateFactory)0x004DA750)
#define MD_FACTORY_4D7D30       (&::game::states::addons::CStateMDBriefing::Create) /* 0x4D7D30 */
#define MD_FACTORY_4DA2F0       ((GameStateFactory)0x004DA2F0)

/* 0x4D9DC0 */
CGameState *CC_CDECL CStateMDCampaigns::Create(int unused) { return new CStateMDCampaigns(unused); }

/* 0x4D9E10: the Mission CD's start screen 0 is shown (through the add-on object), then its dialog is opened */
CStateMDCampaigns::CStateMDCampaigns(int)
{
    g_mdProgress = S4R_GetCampaignProgress(10);
    S4R_Log("mission cd campaigns state created, progress %d", g_mdProgress);
    engine::IGfxEngine *gfx = engine::IGfxEngine::Current();
    if (gfx == nullptr || !gfx->IsGuiMode())
        S4R_SetGuiGfxMode(-1);
    ::addons::CMissionCD::Current()->ShowStartScreen(0, (int)(uintptr_t)MDCampaignsDialogProc);
    Open();
}

/* 0x4D9EC0 */
CStateMDCampaigns::~CStateMDCampaigns() { engine::IGuiEngine::Current()->CloseDialog(0); }

/* 0x4DA250 */
void CStateMDCampaigns::Open() { engine::IGuiEngine::Current()->OpenDialog(0, MDCampaignsDialogProc); }

/* 0x4DA1E0: a frame at most every 30 ms (the first call starts the clock) */
bool CStateMDCampaigns::Run()
{
    if (!(g_mdRenderInit & 1)) {
        g_mdRenderInit |= 1;
        g_mdLastRender = timeGetTime();
    }
    DWORD now = timeGetTime();
    if (g_mdLastRender + 30 < now) {
        g_mdLastRender = timeGetTime();
        engine::IGuiEngine::Current()->RenderGui();
        engine::IGfxEngine::Current()->RenderFrame(false, false);
        engine::IGfxEngine::Current()->ShowFrame();
    }
    return true;
}

/* the states are pushed at the end of the list (StateList_PushBack) or after the current one (PushState) */
static void PushBackState(GameStateFactory factory, int param)
{
    GameState state = {factory, param};
    g_stateList->PushBack(&state);
}

/* the AI level (dialog 7) is written to Config\GameSettings.cfg when it changed since the last save */
static void SaveAILevelIfChanged()
{
    if (g_localAILevel != g_aiLevelSaved) {
        g_aiLevelSaved = g_localAILevel;
        S4R_SaveGameSettings();
    }
}

/* 0x4D9F10: Esc (key 0xB) sends command 0x1B5A; each command first saves the AI level, then leaves the menu or
 * pushes one of the Mission CD's states (the pushes are appended to the list, as CGameStateHandler::PushState) */
bool CStateMDCampaigns::HandleEvent(const CEvn_Event *ev)
{
    switch (ev->type) {
    case EV_KEY_B: /* Esc */
        if ((ev->wParam & 0xFFFF) != VK_ESC)
            return false;
        S4R_SendCommand(CMD_MD_MAIN_MENU);
        return true;
    case CMD_MD_MAIN_MENU: /* 0x1B5A: back to the main menu's screens */
        SaveAILevelIfChanged();
        engine::IGuiEngine::Current()->CloseDialog(0);
        ::addons::CMissionCD::Current()->ShowMainScreen(0, (int)(uintptr_t)MAIN_SCREEN_PROC);
        PushBackState(STATE_MAIN_MENU, 0);
        break;
    case CMD_MD_STATE_5B: /* 0x1B5B */
        SaveAILevelIfChanged();
        PushBackState(MD_FACTORY_4D99E0, 0);
        break;
    case CMD_MD_STATE_5C: /* 0x1B5C */
        SaveAILevelIfChanged();
        CGameStateHandler::PushState(MD_FACTORY_4D9610, 0);
        break;
    case CMD_MD_STATE_5D: /* 0x1B5D */
        SaveAILevelIfChanged();
        PushBackState(MD_FACTORY_4DA750, 0);
        break;
    case CMD_MD_STATE_5E: /* 0x1B5E */
        SaveAILevelIfChanged();
        CGameStateHandler::PushStateInlined(MD_FACTORY_4D7D30, 10);
        break;
    case CMD_MD_STATE_5F: /* 0x1B5F */
        SaveAILevelIfChanged();
        CGameStateHandler::PushState(MD_FACTORY_4DA2F0, 0);
        break;
    default:
        return false;
    }
    g_stateListChanged = 1;
    return true;
}

/* hook entry points: qualified calls with `this` in ECX, see CGameState.hpp */
bool CC_THISCALL S4R_CStateMDCampaigns_HandleEvent(CStateMDCampaigns *self, const CEvn_Event *ev) { return self->CStateMDCampaigns::HandleEvent(ev); }
CStateMDCampaigns *CC_THISCALL S4R_CStateMDCampaigns_ctor(CStateMDCampaigns *self, int unused) { return new (self) CStateMDCampaigns(unused); }
void CC_THISCALL S4R_CStateMDCampaigns_dtor(CStateMDCampaigns *self) { self->CStateMDCampaigns::~CStateMDCampaigns(); }
CStateMDCampaigns *CC_THISCALL S4R_CStateMDCampaigns_DeletingDtor(CStateMDCampaigns *self, int flags)
{
    self->CStateMDCampaigns::~CStateMDCampaigns();
    if (flags & 1)
        operator delete(self);
    return self;
}
bool CC_THISCALL S4R_CStateMDCampaigns_Run(CStateMDCampaigns *self) { return self->CStateMDCampaigns::Run(); }
void CC_THISCALL S4R_CStateMDCampaigns_Open(CStateMDCampaigns *self) { self->CStateMDCampaigns::Open(); }
