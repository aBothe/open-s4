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
#include "msvc6.h"
#include "config/CConfigManager.hpp"
#include "game/SendCommand.hpp"
#include "resources/GuiSound.hpp"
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
#include "game/GuiRefresh.hpp"
#include "engine/GuiDialog.hpp"

using engine::CEvn_Event;
using ::game::states::CGameState;
using ::game::CGameStateHandler;
using ::game::states::addons::CStateAOCampaigns;

#define AO_MAIN_SCREEN_PROC     S4R_MainScreenDialogProc /* 0x540420: the main menu's screens (ShowMainScreen) */
#define CMD_AO_LEAVE            0x1F42
#define CMD_AO_STATE_43         0x1F43
#define CMD_AO_STATE_44         0x1F44
#define CMD_AO_STATE_45         0x1F45
#define CMD_AO_STATE_46         0x1F46
#define CMD_AO_STATE_48         0x1F48
#define CMD_AO_STATE_51         0x1F51

/* a button of the campaigns menu: GUI sound 2, then the command goes to the event engine */
static void AOCampaignsButtonCommand(unsigned cmd)
{
    S4R_GuiSound(2);
    S4R_SendCommand(cmd);
}

/* 0x530D60 (GuiDialogProc of dialog 0 = the add-on's main screen, cdecl, three arguments: event, ctrl, param; ret; returns al).
 * Without the event engine it returns false. Events: 0 the texts (0x530CC0); 1 GuiSound 1 when bit 16 of ctrl is set, else 0;
 * 3 the buttons (ctrl & 0xFFFF): 0x3B sends 0x1F42 (back to the main menu), 0x3C 0x1F43 (Roman), 0x3D 0x1F45, 0x3E 0x1F44,
 * 0x3F 0x1F51, 0x42 0x1F46, 0x4C 0x1F48; 0x40 and 0x41 set the chosen AI level to 0 and 1; each plays GuiSound 2 first; the
 * controls 0x43 to 0x4B do nothing; 8 and 9 set the tooltip (or the extended one) to the text of param, -1 is blank.
 * Every other event returns true with nothing done. */
bool CC_CDECL S4R_CStateAOCampaigns_DialogProc(int event, int ctrl, int param)
{
    if (engine::IEventEngine::Current() == NULL)
        return false;
    switch (event) {
    case 0:
        S4R_RefreshDialog0Texts();
        break;
    case 1:
        S4R_GuiSound((((unsigned)ctrl >> 16) & 1) != 0 ? 1 : 0);
        break;
    case 3:
        switch (ctrl & 0xFFFF) {
        case 0x3B:
            AOCampaignsButtonCommand(CMD_AO_LEAVE);
            break;
        case 0x3C:
            AOCampaignsButtonCommand(CMD_AO_STATE_43);
            break;
        case 0x3D:
            AOCampaignsButtonCommand(CMD_AO_STATE_45);
            break;
        case 0x3E:
            AOCampaignsButtonCommand(CMD_AO_STATE_44);
            break;
        case 0x3F:
            AOCampaignsButtonCommand(CMD_AO_STATE_51);
            break;
        case 0x40:
            S4R_GuiSound(2);
            ::game::CGameSettings::ChosenAILevel() = 0;
            break;
        case 0x41:
            S4R_GuiSound(2);
            ::game::CGameSettings::ChosenAILevel() = 1;
            break;
        case 0x42:
            AOCampaignsButtonCommand(CMD_AO_STATE_46);
            break;
        case 0x4C:
            AOCampaignsButtonCommand(CMD_AO_STATE_48);
            break;
        default:
            break;
        }
        break;
    case 8:
        SetTooltip(param);
        break;
    case 9:
        SetTooltipExt(param);
        break;
    default:
        break;
    }
    return true;
}

/* 0x4BF450 */
CGameState *CC_CDECL CStateAOCampaigns::Create(int unused) { return new CStateAOCampaigns(unused); }

/* 0x4BF4B0: the add-on's start screen 0 is shown (through the add-on object), then its dialog is opened */
CStateAOCampaigns::CStateAOCampaigns(int)
{
    SetGuiModeIfNeeded();
    ::addons::CAddOn::Current()->ShowStartScreen(engine::GuiDialog::Dialog00, (int)(uintptr_t)S4R_CStateAOCampaigns_DialogProc);
    Open();
}

/* 0x4BF550 */
CStateAOCampaigns::~CStateAOCampaigns() { engine::IGuiEngine::Current()->CloseDialog(engine::GuiDialog::Dialog00); }

/* 0x4BF940 */
void CStateAOCampaigns::Open() { engine::IGuiEngine::Current()->OpenDialog(engine::GuiDialog::Dialog00, S4R_CStateAOCampaigns_DialogProc); }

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
        engine::IGuiEngine::Current()->CloseDialog(engine::GuiDialog::Dialog00);
        ::addons::CAddOn::Current()->ShowMainScreen(engine::GuiDialog::Dialog00, (int)(uintptr_t)AO_MAIN_SCREEN_PROC);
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