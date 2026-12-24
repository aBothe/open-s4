/**
 * @file CStateAOCampaigns.cpp
 * @brief CStateAOCampaigns (0x4BF450-0x4BF8D0, vtable 0x5D85E0)
 * @details
 *   the Add-On campaigns menu (dialog 0 of the add-on start screens, procedure 0x530D60 original): constructor, Open, Run and HandleEvent (commands 0x1F42-0x1F51: AI level saved, states pushed). The commands were wrong at first (0x1F37 and 0x1F38 instead of 0x1F42 back to the main menu and 0x1F43 for the Roman campaign: the original's dispatch subtracts 0x0B from the event type first), so Esc did nothing and the Roman icon did not open. Fixed; checked against the original: Esc (main menu), the Roman, Trojan, Viking and the third icon (same screenshots), Roman mission 1 (same briefing).
 */

/*
 * CStateAOCampaigns.cpp - CStateAOCampaigns, the add-on campaigns menu (dialog 0 of the add-on start screens)
 */
#include "game/states/campaigns/CStateAOCampaignRoman.hpp"
#include "game/CGameSettings.hpp"
#include "game/states/campaigns/CStateAOCampaignMayan.hpp"
#include "game/states/campaigns/CStateAOCampaignViking.hpp"
#include "game/states/campaigns/CStateAOCampaignTrojan.hpp"
#include "game/states/campaigns/CStateAOCampaignsSettle.hpp"
#include "s4.h"
#include "addons/CAddOn.hpp"
#include "engine/IGuiEngine.hpp"
#include "engine/IGfxEngine.hpp"
#include "game/states/MenuStateCommon.hpp"
#include "engine/IEventEngine.hpp"
#include "game/states/CGameState.hpp"
#include "game/CGameStateHandler.hpp"
#include "game/states/campaigns/CStateAOCampaigns.hpp"
#include "game/StateList.hpp"
#include "game/GameState.hpp"
#include "game/states/CStateMainMenu.hpp"

using engine::CEvn_Event;
using ::game::states::CGameState;
using ::game::CGameStateHandler;
using ::game::states::addons::CStateAOCampaigns;

#define AOCampaignsDialogProc   ((GuiDialogProc)0x00530D60) /* original: the add-on's main screen */
#define AO_MAIN_SCREEN_PROC     S4R_MainScreenDialogProc /* 0x540420: the main menu's screens (ShowMainScreen) */
#define CMD_AO_LEAVE            0x1F42
#define CMD_AO_STATE_43         0x1F43
#define CMD_AO_STATE_44         0x1F44
#define CMD_AO_STATE_45         0x1F45
#define CMD_AO_STATE_46         0x1F46
#define CMD_AO_STATE_51         0x1F51

/* 0x4BF450 */
CGameState *CC_CDECL CStateAOCampaigns::Create(int unused) { return new CStateAOCampaigns(unused); }

/* 0x4BF4B0: the add-on's start screen 0 is shown (through the add-on object), then its dialog is opened */
CStateAOCampaigns::CStateAOCampaigns(int)
{
    /* the game's vtable 0x005D85E0 replaces the compiled one: the game's dynamic_cast reads the RTTI locator at vptr[-1] (see CStateMDRandomMapParameters) */
    *(void **)this = (void *)0x005D85E0;
    SetGuiModeIfNeeded();
    ::addons::CAddOn::Current()->ShowStartScreen(0, (int)(uintptr_t)AOCampaignsDialogProc);
    Open();
}

/* 0x4BF550 */
CStateAOCampaigns::~CStateAOCampaigns() { engine::IGuiEngine::Current()->CloseDialog(0); }

/* 0x4BF940 */
void CStateAOCampaigns::Open() { engine::IGuiEngine::Current()->OpenDialog(0, AOCampaignsDialogProc); }

/* 0x4BF8D0: a frame at most every 30 ms (the first call starts the clock) */
bool CStateAOCampaigns::Run()
{
    if (!(CStateAOCampaigns::RenderInit() & 1)) {
        CStateAOCampaigns::RenderInit() |= 1;
        CStateAOCampaigns::LastRender() = timeGetTime();
    }
    DWORD now = timeGetTime();
    if (CStateAOCampaigns::LastRender() + 30 < now) {
        CStateAOCampaigns::LastRender() = timeGetTime();
        engine::IGuiEngine::Current()->RenderGui();
        engine::IGfxEngine::Current()->RenderFrame(false, false);
        engine::IGfxEngine::Current()->ShowFrame();
    }
    return true;
}

/* the AI level (dialog 7) is written to Config\GameSettings.cfg when it changed since the last save */
static void SaveAILevelIfChanged()
{
    if (::game::CGameSettings::ChosenAILevel() != ::game::CGameSettings::ConfiguredAILevel()) {
        ::game::CGameSettings::ConfiguredAILevel() = ::game::CGameSettings::ChosenAILevel();
        S4R_SaveGameSettings();
    }
}

/* the states are pushed at the end of the list (StateList_PushBack) or after the current one (PushState) */
static void PushBackState(GameStateFactory factory, int param)
{
    GameState state = {factory, param};
    ::game::StateList::Instance().PushBack(&state);
}

/* 0x4BF5A0 */
bool CStateAOCampaigns::HandleEvent(const CEvn_Event *ev)
{
    switch (ev->type) {
    case EV_KEY_B: /* Esc: the add-on menu is left by command 0x1F42 (the original's dispatch subtracts 0x0B first) */
        if ((ev->wParam & 0xFFFF) != VK_ESC)
            return false;
        S4R_SendCommand(CMD_AO_LEAVE);
        return true;
    case CMD_AO_LEAVE: /* 0x1F42: back to the main menu's screens (0x4BF61B) */
        SaveAILevelIfChanged();
        engine::IGuiEngine::Current()->CloseDialog(0);
        ::addons::CAddOn::Current()->ShowMainScreen(0, (int)(uintptr_t)AO_MAIN_SCREEN_PROC);
        PushBackState(&::game::states::menus::CStateMainMenu::Create, 0);
        break;
    case CMD_AO_STATE_43: /* 0x1F43: the Roman campaign screen (0x4BF5E8, the icon's command) */
        SaveAILevelIfChanged();
        PushBackState(&game::states::addons::CStateAOCampaignRoman::Create, 0);
        break;
    case CMD_AO_STATE_44: /* 0x1F44 */
        SaveAILevelIfChanged();
        CGameStateHandler::PushState(&game::states::addons::CStateAOCampaignMayan::Create, 0);
        break;
    case CMD_AO_STATE_45: /* 0x1F45 */
        SaveAILevelIfChanged();
        PushBackState(&game::states::addons::CStateAOCampaignViking::Create, 0);
        break;
    case CMD_AO_STATE_46: /* 0x1F46 */
        SaveAILevelIfChanged();
        CGameStateHandler::PushState(&game::states::addons::CStateAOCampaignTrojan::Create, 0);
        break;
    case CMD_AO_STATE_51: /* 0x1F51 */
        SaveAILevelIfChanged();
        CGameStateHandler::PushStateInlined(&game::states::addons::CStateAOCampaignsSettle::Create, 0);
        break;
    default:
        return false;
    }
    ::game::CGameStateHandler::StateListChanged() = 1;
    return true;
}

/* hook entry point: qualified call with `this` in ECX, see CGameState.hpp */
bool CC_THISCALL S4R_CStateAOCampaigns_HandleEvent(CStateAOCampaigns *self, const CEvn_Event *ev) { return self->CStateAOCampaigns::HandleEvent(ev); }

/* hook entry points: qualified calls with `this` in ECX, see CGameState.hpp */
CStateAOCampaigns *CC_THISCALL S4R_CStateAOCampaigns_ctor(CStateAOCampaigns *self, int unused) { return new (self) CStateAOCampaigns(unused); }
void CC_THISCALL S4R_CStateAOCampaigns_dtor(CStateAOCampaigns *self) { self->CStateAOCampaigns::~CStateAOCampaigns(); }
CStateAOCampaigns *CC_THISCALL S4R_CStateAOCampaigns_DeletingDtor(CStateAOCampaigns *self, int flags)
{
    self->CStateAOCampaigns::~CStateAOCampaigns();
    if (flags & 1)
        operator delete(self);
    return self;
}
bool CC_THISCALL S4R_CStateAOCampaigns_Run(CStateAOCampaigns *self) { return self->CStateAOCampaigns::Run(); }
void CC_THISCALL S4R_CStateAOCampaigns_Open(CStateAOCampaigns *self) { self->CStateAOCampaigns::Open(); }