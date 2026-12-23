/**
 * @file CStateXMD3Campaigns.cpp
 * @brief CStateXMD3Campaigns (factory 0x4DF860, ctor 0x4DF8C0, dtors 0x4DF980/0x4DF9A0, Run 0x4DFC90, HandleEvent 0x4DF9F0, Open 0x4DFD00, InitButtons 0x549D10, dialog 0x549D70; vtable 0x5DA824)
 * @details
 *   the Mission CD 3 campaigns menu ("Große Feldzüge"): events 0x251E..0x2521 (missions; 0x2520/0x2521 push campaigns 0x17/0x18), back 0x2522. Same code as CStateMD2Campaigns with the Mission CD 3 constants. Not run in the game (files missing here); same corrupt screen as the original with the bypass.
 */

/*
 * CStateXMD3Campaigns.cpp - CStateXMD3Campaigns, the Mission CD 3 campaigns menu (dialog 0 of the Mission CD 3 start screens,
 * procedure 0x549D70). Same code as CStateMD2Campaigns (the Mission CD 2 version), with the Mission CD 3 constants: the
 * events 0x251E..0x2522, the campaigns 0x15..0x18, and the control ids 0xB78.. (no progress-driven visibility).
 */
#include "game/states/campaigns/CStateXMD3Briefing.hpp"
#include "game/CGameSettings.hpp"
#include "s4.h"
#include "addons/CMissionCD3.hpp"
#include "engine/IGuiEngine.hpp"
#include "engine/IGfxEngine.hpp"
#include "engine/IEventEngine.hpp"
#include "game/states/MenuStateCommon.hpp"
#include "game/states/CGameState.hpp"
#include "game/CGameStateHandler.hpp"
#include "game/StateList.hpp"
#include "game/states/campaigns/CStateXMD3Campaigns.hpp"
#include "resources/CTextManager.hpp"
#include "game/GameState.hpp"

using engine::CEvn_Event;
using ::game::states::CGameState;
using ::game::CGameStateHandler;
using ::game::states::addons::CStateXMD3Campaigns;

#define XMD3C_DLG                0        /* the campaigns screen (dialog 0) */
#define XMD3C_PROC               ((GuiDialogProc)&CStateXMD3Campaigns::DialogProc) /* 0x549D70 */
#define XMD3C_CTRL_CLICK_BASE    0xB78    /* click table: index = control - 0xB78, 0..18 */
#define XMD3C_CTRL_LEVEL0        0xB78    /* the AI level 0 button; 0xB79 is level 1 */
#define XMD3C_CTRL_LEVEL1        0xB79
#define XMD3C_CLICK_COUNT        19
#define XMD3C_MAIN_SCREEN_PROC   S4R_MainScreenDialogProc       /* 0x540420 */

/* the events (CEvn_Event type) of the buttons and of the campaign states */
#define XMD3C_EV_MISSION_1E      0x251E   /* controls 0xB7B..0xB7E (wParam 0..3): no handler here */
#define XMD3C_EV_MISSION_1F      0x251F   /* controls 0xB7F..0xB82 (wParam 0..3): no handler here */
#define XMD3C_EV_CAMPAIGN_18     0x2521   /* controls 0xB83..0xB86 (wParam = mission): push campaign 0x18 (inline) */
#define XMD3C_EV_CAMPAIGN_17     0x2520   /* controls 0xB87..0xB8A (wParam = mission): push campaign 0x17 */
#define XMD3C_EV_CAMPAIGN_15     0x2513   /* campaign 0x15, pushed at the end of the list (PushBack) */
#define XMD3C_EV_CAMPAIGN_16     0x2514   /* campaign 0x16 (PushState) */
#define XMD3C_CMD_BACK           0x2522   /* back to the main menu (Esc sends it too) */

#define XMD3C_CAMPAIGN_15        0x15
#define XMD3C_CAMPAIGN_16        0x16
#define XMD3C_CAMPAIGN_17        0x17
#define XMD3C_CAMPAIGN_18        0x18

#define g_xmd3CampRenderInit     GAME_VAR(uint8_t, 0x007B89AA) /* bit 0: the last render time is set */
#define g_xmd3CampLastRender     GAME_VAR(DWORD, 0x007B89AC)
#define g_xmd3ProgressCamp15     GAME_VAR(int, 0x007B4548)     /* GetCampaignProgress(0x15) */
#define g_xmd3ProgressCamp17     GAME_VAR(int, 0x007B4550)     /* GetCampaignProgress(0x17) */
#define g_xmd3ProgressCamp16     GAME_VAR(int, 0x007B454C)     /* GetCampaignProgress(0x16) */
#define g_xmd3ProgressCamp18     GAME_VAR(int, 0x007B4554)     /* GetCampaignProgress(0x18) */

/* the click events of controls 0xB7A..0xB8A (index = control - 0xB78): type and wParam. Index 0 and 1 set the AI level. */
struct XMD3ClickEvent {
    unsigned type;
    unsigned wParam;
};
static const XMD3ClickEvent kXmd3ClickEvents[XMD3C_CLICK_COUNT] = {
    {0, 0},                                  /* 0xB78: AI level 0, see DialogProc */
    {0, 0},                                  /* 0xB79: AI level 1 */
    {XMD3C_CMD_BACK, 0},                     /* 0xB7A: back */
    {XMD3C_EV_MISSION_1E, 0},                /* 0xB7B */
    {XMD3C_EV_MISSION_1E, 1},                /* 0xB7C */
    {XMD3C_EV_MISSION_1E, 2},                /* 0xB7D */
    {XMD3C_EV_MISSION_1E, 3},                /* 0xB7E */
    {XMD3C_EV_MISSION_1F, 0},                /* 0xB7F */
    {XMD3C_EV_MISSION_1F, 1},                /* 0xB80 */
    {XMD3C_EV_MISSION_1F, 2},                /* 0xB81 */
    {XMD3C_EV_MISSION_1F, 3},                /* 0xB82 */
    {XMD3C_EV_CAMPAIGN_18, 0},               /* 0xB83 */
    {XMD3C_EV_CAMPAIGN_18, 1},               /* 0xB84 */
    {XMD3C_EV_CAMPAIGN_18, 2},               /* 0xB85 */
    {XMD3C_EV_CAMPAIGN_18, 3},               /* 0xB86 */
    {XMD3C_EV_CAMPAIGN_17, 0},               /* 0xB87 */
    {XMD3C_EV_CAMPAIGN_17, 1},               /* 0xB88 */
    {XMD3C_EV_CAMPAIGN_17, 2},               /* 0xB89 */
    {XMD3C_EV_CAMPAIGN_17, 3},               /* 0xB8A */
};

/* 0x4DF860: the state factory (cdecl, one parameter; the 4-byte object of the 0x4DF8C0 ctor) */
CGameState *CC_CDECL CStateXMD3Campaigns::Create(int unused) { return new CStateXMD3Campaigns(unused); }

/* 0x4DF8C0: the start screen 0 of the Mission CD 3 is shown, the progress of the four campaigns is read, then the dialog opens.
   The original stores the progress in the order 0x15, 0x17, 0x16, 0x18 (see the defines above). */
CStateXMD3Campaigns::CStateXMD3Campaigns(int)
{
    /* the game's vtable 0x005DA824 replaces the compiled one (see CStateMDCampaigns.cpp) */
    *(void **)this = (void *)0x005DA824;
    engine::IGfxEngine *gfx = engine::IGfxEngine::Current();
    if (gfx == nullptr || !gfx->IsGuiMode())
        S4R_SetGuiGfxMode(-1);
    ::addons::CMissionCD3::Current()->ShowStartScreen(XMD3C_DLG, (int)(uintptr_t)XMD3C_PROC);
    g_campaignMenu_7B44F0 = 0x19;
    g_xmd3ProgressCamp15 = S4R_GetCampaignProgress(XMD3C_CAMPAIGN_15);
    g_xmd3ProgressCamp17 = S4R_GetCampaignProgress(0x17);
    g_xmd3ProgressCamp16 = S4R_GetCampaignProgress(0x16);
    g_xmd3ProgressCamp18 = S4R_GetCampaignProgress(XMD3C_CAMPAIGN_18);
    Open();
}

/* 0x4DF9A0: the dialog 0 is closed (the vtable is set back to the base state 0x5D816C by the compiler) */
CStateXMD3Campaigns::~CStateXMD3Campaigns() { engine::IGuiEngine::Current()->CloseDialog(XMD3C_DLG); }

/* 0x4DFD00: the dialog 0 with the campaigns procedure */
void CStateXMD3Campaigns::Open() { engine::IGuiEngine::Current()->OpenDialog(XMD3C_DLG, XMD3C_PROC); }

/* 0x4DFC90: a frame at most every 30 ms */
bool CStateXMD3Campaigns::Run()
{
    RenderMenu(g_xmd3CampRenderInit, g_xmd3CampLastRender);
    return true;
}

/* the states pushed at the end of the list (StateList_PushBack) or after the current one (PushState); the pairing is the
   shape of the sibling's code, the same as CStateMD2Campaigns */
static void PushBackState(GameStateFactory factory, int param)
{
    GameState state = {factory, param};
    ::game::StateList::Instance().PushBack(&state);
}

/* the AI level (dialog 7) is written to the config when it changed since the last save */
static void SaveAILevelIfChanged()
{
    if (::game::CGameSettings::ChosenAILevel() != ::game::CGameSettings::ConfiguredAILevel()) {
        ::game::CGameSettings::ConfiguredAILevel() = ::game::CGameSettings::ChosenAILevel();
        S4R_SaveGameSettings();
    }
}

/* 0x549D10: the difficulty radio group (the chosen AI level selects its button). Nothing is done without a text manager. */
void CStateXMD3Campaigns::InitButtons()
{
    if (resources::CTextManager::Current() == nullptr)
        return;
    engine::IGuiEngine::Current()->ResetRadioGroup(XMD3C_DLG, XMD3C_CTRL_LEVEL1);
    engine::IGuiEngine::Current()->SelectControl(XMD3C_DLG, ::game::CGameSettings::ChosenAILevel() != 0 ? XMD3C_CTRL_LEVEL1 : XMD3C_CTRL_LEVEL0, true);
}

/* 0x4DF9F0: Esc (key 0xB) sends the back event; the campaign events push a state with the mission in the high word of the
   parameter (param = wParam << 16 | campaign). Back does not save the AI level (the same path as the Mission CD 2 version). */
bool CStateXMD3Campaigns::HandleEvent(const CEvn_Event *ev)
{
    switch (ev->type) {
    case EV_KEY_B: /* Esc */
        if ((ev->wParam & 0xFFFF) != VK_ESC)
            return false;
        S4R_SendCommand(XMD3C_CMD_BACK);
        return true;
    case XMD3C_EV_CAMPAIGN_15: { /* 0x2513: campaign 0x15, pushed at the end of the list */
        SaveAILevelIfChanged();
        int param = (int)((ev->wParam << 16) | XMD3C_CAMPAIGN_15);
        PushBackState(&game::states::addons::CStateXMD3Briefing::Create, param);
        break;
    }
    case XMD3C_EV_CAMPAIGN_16: { /* 0x2514: campaign 0x16, pushed after the current state */
        SaveAILevelIfChanged();
        int param = (int)((ev->wParam << 16) | XMD3C_CAMPAIGN_16);
        CGameStateHandler::PushState(&game::states::addons::CStateXMD3Briefing::Create, param);
        break;
    }
    case XMD3C_EV_CAMPAIGN_17: { /* 0x2520: campaign 0x17 */
        SaveAILevelIfChanged();
        int param = (int)((ev->wParam << 16) | XMD3C_CAMPAIGN_17);
        CGameStateHandler::PushState(&game::states::addons::CStateXMD3Briefing::Create, param);
        break;
    }
    case XMD3C_EV_CAMPAIGN_18: { /* 0x2521: campaign 0x18, the original pushes it inline (PushStateInlined) */
        SaveAILevelIfChanged();
        int param = (int)((ev->wParam << 16) | XMD3C_CAMPAIGN_18);
        CGameStateHandler::PushStateInlined(&game::states::addons::CStateXMD3Briefing::Create, param);
        break;
    }
    case XMD3C_CMD_BACK: /* 0x2522: back to the main menu's screens */
        engine::IGuiEngine::Current()->CloseDialog(XMD3C_DLG);
        ::addons::CMissionCD3::Current()->ShowMainScreen(XMD3C_DLG, (int)(uintptr_t)XMD3C_MAIN_SCREEN_PROC);
        PushBackState(STATE_MAIN_MENU, 0);
        break;
    default:
        return false;
    }
    g_stateListChanged = 1;
    return true;
}

/* 0x549D70: dialog 0 of the Mission CD 3 start screens. Open (0): InitButtons. Hover (1): the sound by bit 16 of param.
   Click (3): the sound 2 (for the controls 0xB78..0xB8A), then the table: the AI level (0xB78, 0xB79 set ChosenAILevel()),
   the back event 0x2522 (0xB7A), and the mission events (see kXmd3ClickEvents). Tooltips (8, 9): the text of param, or the
   empty text for -1. Handled events return true. */
bool CC_CDECL CStateXMD3Campaigns::DialogProc(int event, int ctrl, int param)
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
        unsigned index = (unsigned)(ctrl & 0xFFFF) - XMD3C_CTRL_CLICK_BASE;
        if (index >= XMD3C_CLICK_COUNT)
            break;
        S4R_GuiSound(2);
        if (index == 0) {
            ::game::CGameSettings::ChosenAILevel() = 0;
        } else if (index == 1) {
            ::game::CGameSettings::ChosenAILevel() = 1;
        } else {
            S4R_SendCommand(kXmd3ClickEvents[index].type, kXmd3ClickEvents[index].wParam, 0);
        }
        break;
    }
    case GUI_EVENT_TOOLTIP: {
        engine::IGuiEngine *gui = engine::IGuiEngine::Current();
        if (param == -1)
            gui->SetTooltip(g_emptyText);
        else
            gui->SetTooltip(resources::CTextManager::Current()->GetText(param));
        break;
    }
    case GUI_EVENT_TOOLTIP_EXT: {
        engine::IGuiEngine *gui = engine::IGuiEngine::Current();
        if (param == -1)
            gui->SetTooltipExt(g_emptyText);
        else
            gui->SetTooltipExt(resources::CTextManager::Current()->GetText(param));
        break;
    }
    default:
        break;
    }
    return true;
}

/* hook entry points: qualified calls with `this` in ECX, see CStateMDCampaigns.cpp */
void CC_CDECL S4R_CStateXMD3Campaigns_InitButtons() { CStateXMD3Campaigns::InitButtons(); }
bool CC_THISCALL S4R_CStateXMD3Campaigns_HandleEvent(CStateXMD3Campaigns *self, const CEvn_Event *ev) { return self->CStateXMD3Campaigns::HandleEvent(ev); }
bool CC_THISCALL S4R_CStateXMD3Campaigns_Run(CStateXMD3Campaigns *self) { return self->CStateXMD3Campaigns::Run(); }
CStateXMD3Campaigns *CC_THISCALL S4R_CStateXMD3Campaigns_ctor(CStateXMD3Campaigns *self, int unused) { return new (self) CStateXMD3Campaigns(unused); }
void CC_THISCALL S4R_CStateXMD3Campaigns_dtor(CStateXMD3Campaigns *self) { self->CStateXMD3Campaigns::~CStateXMD3Campaigns(); }
CStateXMD3Campaigns *CC_THISCALL S4R_CStateXMD3Campaigns_DeletingDtor(CStateXMD3Campaigns *self, int flags)
{
    self->CStateXMD3Campaigns::~CStateXMD3Campaigns();
    if (flags & 1)
        operator delete(self);
    return self;
}
void CC_THISCALL S4R_CStateXMD3Campaigns_Open(CStateXMD3Campaigns *self) { self->CStateXMD3Campaigns::Open(); }
