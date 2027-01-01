/**
 * @file CStateMDCampaigns.cpp
 * @brief CStateMDCampaigns (0x4D9DB0-0x4DA250, vtable 0x5D9E68)
 * @details
 *   the Mission CD campaigns menu (dialog 0 of the Mission CD start screens, procedure 0x5462B0 original). Commands 0x1B5A-0x1B5F: back to the main menu (Esc sends 0x1B5A too) and the pushes of the Mission CD's states (the campaign factories are the four CStateMDCampaign* files; 0x4D7D30 is CStateMDBriefing). Checked in game: the menu opens from "Mission CD", Esc returns to the main menu, and the Roman figure opens the Roman campaign screen (a state pushed by the menu).
 */

/*
 * CStateMDCampaigns.cpp - CStateMDCampaigns, the Mission CD campaigns menu (dialog 0 of the Mission CD start screens)
 */
#include "msvc6.h"
#include "config/CConfigManager.hpp"
#include "game/CGameStateHandler_Render.hpp"
#include "game/SendCommand.hpp"
#include "game/states/campaigns/CStateCampaign3X3.hpp"
#include "resources/GuiSound.hpp"
#include "game/CGameSettings.hpp"
#include "addons/CMissionCD.hpp"
#include "engine/IGuiEngine.hpp"
#include "engine/IGfxEngine.hpp"
#include "game/states/MenuStateCommon.hpp"
#include "engine/IEventEngine.hpp"
#include "game/states/CGameState.hpp"
#include "game/CGameStateHandler.hpp"
#include "game/states/campaigns/CStateMDCampaigns.hpp"
#include "game/states/campaigns/CStateMDBriefing.hpp"
#include "game/states/campaigns/CStateMDCampaignRoman.hpp"
#include "game/states/campaigns/CStateMDCampaignMayan.hpp"
#include "game/states/campaigns/CStateMDCampaignViking.hpp"
#include "game/states/campaigns/CStateMDCampaignsEcoConflict.hpp"
#include "resources/CTextManager.hpp"
#include "game/StateList.hpp"
#include "game/GameState.hpp"
#include "game/states/CStateMainMenu.hpp"
#include "engine/GuiDialog.hpp"
#include "util/Log.hpp"

using engine::CEvn_Event;
using ::game::states::CGameState;
using ::game::CGameStateHandler;
using ::game::states::addons::CStateMDCampaigns;

#define MDCampaignsDialogProc   ((GuiDialogProc)&CStateMDCampaigns::DialogProc) /* 0x5462B0: dialog 0 of the start screens */
#define MD_HUB_DLG              engine::GuiDialog::Dialog00       /* the campaigns screen (dialog 0) */
#define MD_HUB_CTRL_CLICK_BASE  0x77C   /* click table: index = control - 0x77C, 0..9 (see DialogProc) */
#define MD_HUB_CTRL_PROGRESS    0x77D   /* the briefing button: shown when CStateMDCampaigns::Progress() is not 0 */
#define MD_HUB_CTRL_TITLE       0x782   /* the title (text 0x378) */
#define MD_HUB_CTRL_SUBTITLE    0x781   /* the subtitle (text 0xBAC) */
#define MD_HUB_CTRL_RADIO       0x784   /* the difficulty radio group: 0x783 = AI level 0, 0x784 = AI level 1 */
#define MD_HUB_CTRL_LEVEL0      0x783
#define MD_HUB_TEXT_TITLE       0x378
#define MD_HUB_TEXT_SUBTITLE    0xBAC
#define CMD_MD_HUB_BACK         0x1B5A  /* back to the main menu (control 0x785, Esc too) */
#define CMD_MD_HUB_BRIEFING     0x1B5E  /* the briefing (inlined push of CStateMDBriefing with param 10): control 0x77D */
#define MAIN_SCREEN_PROC        S4R_MainScreenDialogProc /* 0x540420: the main menu's screens (ShowMainScreen) */
#define CMD_MD_MAIN_MENU        0x1B5A /* back to the main menu (Esc sends it too) */
#define CMD_MD_STATE_5B         0x1B5B /* pushes state factory 0x4D99E0 (pushed at the end) */
#define CMD_MD_STATE_5C         0x1B5C /* pushes state factory 0x4D9610 */
#define CMD_MD_STATE_5D         0x1B5D /* pushes state factory 0x4DA750 */
#define CMD_MD_STATE_5E         0x1B5E /* pushes state factory 0x4D7D30 with parameter 10 (inlined push) */
#define CMD_MD_STATE_5F         0x1B5F /* pushes state factory 0x4DA2F0 */
#define MD_FACTORY_4D99E0       (&::game::states::addons::CStateMDCampaignRoman::Create) /* 0x4D99E0 */
#define MD_FACTORY_4D9610       (&::game::states::addons::CStateMDCampaignMayan::Create) /* 0x4D9610 */
#define MD_FACTORY_4DA750       (&::game::states::addons::CStateMDCampaignViking::Create) /* 0x4DA750 */
#define MD_FACTORY_4D7D30       (&::game::states::addons::CStateMDBriefing::Create) /* 0x4D7D30 */
#define MD_FACTORY_4DA2F0       (&::game::states::addons::CStateMDCampaignsEcoConflict::Create) /* 0x4DA2F0 */

/* 0x4D9DC0 */
CGameState *CC_CDECL CStateMDCampaigns::Create(int unused) { return new CStateMDCampaigns(unused); }

/* 0x4D9E10: the Mission CD's start screen 0 is shown (through the add-on object), then its dialog is opened */
CStateMDCampaigns::CStateMDCampaigns(int)
{
    CStateMDCampaigns::Progress() = S4R_GetCampaignProgress(10);
    S4R_Log("mission cd campaigns state created, progress %d", CStateMDCampaigns::Progress());
    engine::IGfxEngine *gfx = engine::IGfxEngine::Current();
    if (gfx == nullptr || !gfx->IsGuiMode())
        S4R_SetGuiGfxMode(engine::ScreenMode::kUnchanged);
    ::addons::CMissionCD::Current()->ShowStartScreen(engine::GuiDialog::Dialog00, (int)(uintptr_t)MDCampaignsDialogProc);
    Open();
}

/* 0x4D9EC0 */
CStateMDCampaigns::~CStateMDCampaigns() { engine::IGuiEngine::Current()->CloseDialog(engine::GuiDialog::Dialog00); }

/* 0x4DA250 */
void CStateMDCampaigns::Open() { engine::IGuiEngine::Current()->OpenDialog(engine::GuiDialog::Dialog00, MDCampaignsDialogProc); }

/* 0x4DA1E0: a frame at most every 30 ms (the first call starts the clock) */
bool CStateMDCampaigns::Run()
{
    if (!(CStateMDCampaigns::RenderInit() & 1)) {
        CStateMDCampaigns::RenderInit() |= 1;
        CStateMDCampaigns::LastRender() = timeGetTime();
    }
    DWORD now = timeGetTime();
    if (CStateMDCampaigns::LastRender() + 30 < now) {
        CStateMDCampaigns::LastRender() = timeGetTime();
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
    ::game::StateList::Instance().PushBack(&state);
}

/* the AI level (dialog 7) is written to Config\GameSettings.cfg when it changed since the last save */
static void SaveAILevelIfChanged()
{
    if (::game::CGameSettings::ChosenAILevel() != ::game::CGameSettings::ConfiguredAILevel()) {
        ::game::CGameSettings::ConfiguredAILevel() = ::game::CGameSettings::ChosenAILevel();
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
        engine::IGuiEngine::Current()->CloseDialog(engine::GuiDialog::Dialog00);
        ::addons::CMissionCD::Current()->ShowMainScreen(engine::GuiDialog::Dialog00, (int)(uintptr_t)MAIN_SCREEN_PROC);
        PushBackState(&::game::states::menus::CStateMainMenu::Create, 0);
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
    ::game::CGameStateHandler::StateListChanged() = 1;
    return true;
}

/* 0x5461F0: the two titles of the screen, the briefing button (shown once the campaign progress is not 0) and the
 * difficulty radio group (the chosen AI level selects its button). Nothing is done without a text manager. */
void CStateMDCampaigns::InitButtons()
{
    resources::CTextManager *texts = resources::CTextManager::Current();
    if (texts == nullptr)
        return;
    engine::IGuiEngine::Current()->SetText(MD_HUB_DLG, MD_HUB_CTRL_TITLE, texts->GetText(MD_HUB_TEXT_TITLE));
    engine::IGuiEngine::Current()->SetText(MD_HUB_DLG, MD_HUB_CTRL_SUBTITLE, texts->GetText(MD_HUB_TEXT_SUBTITLE));
    engine::IGuiEngine::Current()->SetControlVisibility(MD_HUB_DLG, MD_HUB_CTRL_PROGRESS, CStateMDCampaigns::Progress() != 0);
    engine::IGuiEngine::Current()->ResetRadioGroup(MD_HUB_DLG, MD_HUB_CTRL_RADIO);
    engine::IGuiEngine::Current()->SelectControl(MD_HUB_DLG, ::game::CGameSettings::ChosenAILevel() ? MD_HUB_CTRL_RADIO : MD_HUB_CTRL_LEVEL0, true);
}

/* 0x5462B0: dialog 0 of the Mission CD start screens (the campaigns screen). Open: InitButtons. Hover (1): the sound by
 * bit 16 of param. Click (3): the sound 2, then the command of the control: 0x77C Vikings (0x1B5D), 0x77D briefing
 * (0x1B5E), 0x77E Romans (0x1B5B), 0x77F Eco and Conflict (0x1B5F), 0x780 Mayans (0x1B5C), 0x783 / 0x784 the AI level 0 /
 * 1 (ChosenAILevel()), 0x785 back to the main menu (0x1B5A); 0x781 and 0x782 (the titles) do nothing. Tooltips (8, 9): the text
 * of param (param -1 = the empty text) through SetTooltip / SetTooltipExt. Other events: handled (true). */
bool CC_CDECL CStateMDCampaigns::DialogProc(int event, int ctrl, int param)
{
    if (engine::IEventEngine::Current() == nullptr)
        return false;
    switch (event) {
    case GUI_EVENT_OPEN:
        InitButtons();
        break;
    case GUI_EVENT_HOVER:
        S4R_GuiSound(param & 0x10000 ? 1 : 0);
        break;
    case GUI_EVENT_CLICK: {
        unsigned index = (unsigned)(ctrl & 0xFFFF) - MD_HUB_CTRL_CLICK_BASE;
        if (index > 9 || index == 5 || index == 6) /* 0x781, 0x782: titles, no sound */
            break;
        S4R_GuiSound(2);
        switch (index) {
        case 0: S4R_SendCommand(CMD_MD_STATE_5D, 0, 0); break; /* Vikings */
        case 1: S4R_SendCommand(CMD_MD_HUB_BRIEFING, 0, 0); break;
        case 2: S4R_SendCommand(CMD_MD_STATE_5B, 0, 0); break; /* Romans */
        case 3: S4R_SendCommand(CMD_MD_STATE_5F, 0, 0); break; /* Eco and Conflict */
        case 4: S4R_SendCommand(CMD_MD_STATE_5C, 0, 0); break; /* Mayans */
        case 7: ::game::CGameSettings::ChosenAILevel() = 0; break;
        case 8: ::game::CGameSettings::ChosenAILevel() = 1; break;
        case 9: S4R_SendCommand(CMD_MD_HUB_BACK, 0, 0); break;
        default: break;
        }
        break;
    }
    case GUI_EVENT_TOOLTIP: {
        engine::IGuiEngine *gui = engine::IGuiEngine::Current();
        if (param == -1)
            gui->SetTooltip(engine::IGuiEngine::EmptyText());
        else
            gui->SetTooltip(resources::CTextManager::Current()->GetText(param));
        break;
    }
    case GUI_EVENT_TOOLTIP_EXT: {
        engine::IGuiEngine *gui = engine::IGuiEngine::Current();
        if (param == -1)
            gui->SetTooltipExt(engine::IGuiEngine::EmptyText());
        else
            gui->SetTooltipExt(resources::CTextManager::Current()->GetText(param));
        break;
    }
    default:
        break;
    }
    return true;
}

/* hook entry points: qualified calls with `this` in ECX, see CGameState.hpp */
void CC_CDECL S4R_CStateMDCampaigns_InitButtons() { CStateMDCampaigns::InitButtons(); }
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
