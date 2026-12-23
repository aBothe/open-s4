/**
 * @file CStateMD2Campaigns.cpp
 * @brief CStateMD2Campaigns (factory 0x4D77F0, ctor 0x4D7850, dtors 0x4D7910/0x4D7930, Run 0x4D7C20, HandleEvent 0x4D7980, Open 0x4D7C90, InitButtons 0x544190, dialog 0x544550; vtable 0x5D9AD8)
 * @details
 *   the Mission CD 2 campaigns menu ("Die Neue Welt"): progress buttons, AI level, mission events 0x232A..0x232D, back 0x232F; campaigns 0x11..0x14 push the Mission CD 2 briefing. Not run in the game: the add-on's files are missing here (the screen is corrupt in both the rebuilt and the original code, with the bypass).
 */

/*
 * CStateMD2Campaigns.cpp - CStateMD2Campaigns, the Mission CD 2 campaigns menu (dialog 0 of the Mission CD 2 start screens,
 * procedure 0x544550). The buttons send events 0x232A..0x232D (missions of the campaigns) and 0x232F (back).
 */
#include "game/states/campaigns/CStateMD2Briefing.hpp"
#include "game/CGameSettings.hpp"
#include "s4.h"
#include "addons/CMissionCD2.hpp"
#include "engine/IGuiEngine.hpp"
#include "engine/IGfxEngine.hpp"
#include "engine/IEventEngine.hpp"
#include "game/states/MenuStateCommon.hpp"
#include "game/states/CGameState.hpp"
#include "game/CGameStateHandler.hpp"
#include "game/StateList.hpp"
#include "game/states/campaigns/CStateMD2Campaigns.hpp"
#include "resources/CTextManager.hpp"
#include "game/GameState.hpp"

using engine::CEvn_Event;
using ::game::states::CGameState;
using ::game::CGameStateHandler;
using ::game::states::addons::CStateMD2Campaigns;

#define MD2C_DLG                0        /* the campaigns screen (dialog 0) */
#define MD2C_PROC               ((GuiDialogProc)&CStateMD2Campaigns::DialogProc) /* 0x544550 */
#define MD2C_CTRL_CLICK_BASE    0x720    /* click table: index = control - 0x720, 0..22 */
#define MD2C_CTRL_LEVEL0        0x720    /* the AI level 0 button; 0x721 is level 1 */
#define MD2C_CTRL_LEVEL1        0x721
#define MD2C_CTRL_BACK          0x722
#define MD2C_CLICK_COUNT        23
#define MD2C_TEXT_EMPTY_ID      0x6829C4 /* the empty tooltip text (the original's constant string) */

/* the events (CEvn_Event type) of the buttons and of the campaign states */
#define MD2C_EV_MISSION_A       0x232A   /* controls 0x723..0x727 (wParam 0..4); no handler here */
#define MD2C_EV_MISSION_B       0x232B   /* controls 0x728..0x72C (wParam 0..4); no handler here */
#define MD2C_EV_CAMPAIGN_14     0x232D   /* controls 0x72D..0x731 (wParam = mission): push campaign 0x14 */
#define MD2C_EV_CAMPAIGN_13     0x232C   /* controls 0x732..0x736 (wParam = mission): push campaign 0x13 */
#define MD2C_EV_CAMPAIGN_11     0x231F   /* the campaign 0x11 state (PushBack, the same as the back) */
#define MD2C_EV_CAMPAIGN_12     0x2320   /* the campaign 0x12 state (PushState) */
#define MD2C_CMD_BACK           0x232F   /* back to the main menu (Esc sends it too) */

#define MD2C_CAMPAIGN_11        0x11
#define MD2C_CAMPAIGN_12        0x12
#define MD2C_CAMPAIGN_13        0x13
#define MD2C_CAMPAIGN_14        0x14
#define MD2C_MAIN_SCREEN_PROC   S4R_MainScreenDialogProc       /* 0x540420 */
#define MD2C_INIT_TEXT_FIRST    0x18                           /* the value of g_campaignMenu_7B44F0 stored by the ctor */

#define g_md2CampRenderInit     GAME_VAR(uint8_t, 0x007B87B0) /* bit 0: the last render time is set */
#define g_md2CampLastRender     GAME_VAR(DWORD, 0x007B87B4)
#define g_md2ProgressCamp11    GAME_VAR(int, 0x007B4538)     /* GetCampaignProgress(0x11) (A) */
#define g_md2ProgressCamp13    GAME_VAR(int, 0x007B4540)     /* GetCampaignProgress(0x13) (B) */
#define g_md2ProgressCamp12    GAME_VAR(int, 0x007B453C)     /* GetCampaignProgress(0x12) (C) */
#define g_md2ProgressCamp14    GAME_VAR(int, 0x007B4544)     /* GetCampaignProgress(0x14) (D) */

/* the click events of controls 0x722..0x736 (index = control - 0x720): type and wParam. The back button is 0x722. */
struct MD2ClickEvent {
    unsigned type;
    unsigned wParam;
};
static const MD2ClickEvent kMd2ClickEvents[MD2C_CLICK_COUNT] = {
    {0, 0},                                  /* 0x720: AI level 0, see DialogProc */
    {0, 0},                                  /* 0x721: AI level 1 */
    {MD2C_CMD_BACK, 0},                      /* 0x722: back */
    {MD2C_EV_MISSION_A, 0},                  /* 0x723 */
    {MD2C_EV_MISSION_A, 1},                  /* 0x724 */
    {MD2C_EV_MISSION_A, 2},                  /* 0x725 */
    {MD2C_EV_MISSION_A, 3},                  /* 0x726 */
    {MD2C_EV_MISSION_A, 4},                  /* 0x727 */
    {MD2C_EV_MISSION_B, 0},                  /* 0x728 */
    {MD2C_EV_MISSION_B, 1},                  /* 0x729 */
    {MD2C_EV_MISSION_B, 2},                  /* 0x72A */
    {MD2C_EV_MISSION_B, 3},                  /* 0x72B */
    {MD2C_EV_MISSION_B, 4},                  /* 0x72C */
    {MD2C_EV_CAMPAIGN_14, 0},                /* 0x72D */
    {MD2C_EV_CAMPAIGN_14, 1},                /* 0x72E */
    {MD2C_EV_CAMPAIGN_14, 2},                /* 0x72F */
    {MD2C_EV_CAMPAIGN_14, 3},                /* 0x730 */
    {MD2C_EV_CAMPAIGN_14, 4},                /* 0x731 */
    {MD2C_EV_CAMPAIGN_13, 0},                /* 0x732 */
    {MD2C_EV_CAMPAIGN_13, 1},                /* 0x733 */
    {MD2C_EV_CAMPAIGN_13, 2},                /* 0x734 */
    {MD2C_EV_CAMPAIGN_13, 3},                /* 0x735 */
    {MD2C_EV_CAMPAIGN_13, 4},                /* 0x736 */
};

/* 0x4D77F0: the state factory (cdecl, one parameter) */
CGameState *CC_CDECL CStateMD2Campaigns::Create(int unused) { return new CStateMD2Campaigns(unused); }

/* 0x4D7850: the start screen 0 of the Mission CD 2 is shown, the progress of the four campaigns is read, then the dialog opens.
   The original stores the progress into the globals in the order 0x11, 0x13, 0x12, 0x14 (see the defines above). */
CStateMD2Campaigns::CStateMD2Campaigns(int)
{
    /* the game's vtable 0x005D9AD8 replaces the compiled one (see CStateMDCampaigns.cpp) */
    *(void **)this = (void *)0x005D9AD8;
    engine::IGfxEngine *gfx = engine::IGfxEngine::Current();
    if (gfx == nullptr || !gfx->IsGuiMode())
        S4R_SetGuiGfxMode(-1);
    ::addons::CMissionCD2::Current()->ShowStartScreen(MD2C_DLG, (int)(uintptr_t)MD2C_PROC);
    g_campaignMenu_7B44F0 = MD2C_INIT_TEXT_FIRST;
    g_md2ProgressCamp11 = S4R_GetCampaignProgress(MD2C_CAMPAIGN_11);
    g_md2ProgressCamp13 = S4R_GetCampaignProgress(MD2C_CAMPAIGN_13);
    g_md2ProgressCamp12 = S4R_GetCampaignProgress(MD2C_CAMPAIGN_12);
    g_md2ProgressCamp14 = S4R_GetCampaignProgress(MD2C_CAMPAIGN_14);
    Open();
}

/* 0x4D7930: the dialog 0 is closed (the vtable is set back to the base state 0x5D816C by the compiler) */
CStateMD2Campaigns::~CStateMD2Campaigns() { engine::IGuiEngine::Current()->CloseDialog(MD2C_DLG); }

/* 0x4D7C90: the dialog 0 with the campaigns procedure */
void CStateMD2Campaigns::Open() { engine::IGuiEngine::Current()->OpenDialog(MD2C_DLG, MD2C_PROC); }

/* 0x4D7C20: a frame at most every 30 ms */
bool CStateMD2Campaigns::Run()
{
    RenderMenu(g_md2CampRenderInit, g_md2CampLastRender);
    return true;
}

/* the states pushed at the end of the list (StateList_PushBack, the original's 0x4BF960) or after the current one
   (CGameStateHandler::PushState, the original's 0x4BE800); the pairing is the shape of the sibling's code */
static void PushBackState(GameStateFactory factory, int param)
{
    GameState state = {factory, param};
    ::game::StateList::Instance().PushBack(&state);
}

/* the AI level (dialog 7) is written to the config when it changed since the last save (the original's 0x4BF870) */
static void SaveAILevelIfChanged()
{
    if (::game::CGameSettings::ChosenAILevel() != ::game::CGameSettings::ConfiguredAILevel()) {
        ::game::CGameSettings::ConfiguredAILevel() = ::game::CGameSettings::ChosenAILevel();
        S4R_SaveGameSettings();
    }
}

/* the progress visibility helper of InitButtons: visibility of a control, the original passes the flag as a bool */
static void SetVisible(int ctrl, bool on)
{
    engine::IGuiEngine::Current()->SetControlVisibility(MD2C_DLG, ctrl, on);
}

/* 0x544190: the progress visibility of the four campaigns' buttons, then the difficulty radio. Nothing is done
   without a text manager. The visibility groups: campaign 0x11 (A), 0x13 (B), 0x12 (C), 0x14 (D) with the thresholds
   of the original's comparisons (see the notes of the port: >= n, or any value for the raw flags). */
void CStateMD2Campaigns::InitButtons()
{
    if (resources::CTextManager::Current() == nullptr)
        return;
    const int A = g_md2ProgressCamp11, B = g_md2ProgressCamp13, C = g_md2ProgressCamp12, D = g_md2ProgressCamp14;
    SetVisible(0x723, C >= 1 || B >= 1);
    SetVisible(0x72D, C >= 1 || B >= 1);
    SetVisible(0x73B, A >= 1);
    SetVisible(0x73C, A >= 2);
    SetVisible(0x73D, A >= 3);
    SetVisible(0x73E, A >= 4);
    SetVisible(0x727, A >= 4);
    SetVisible(0x724, D != 0); /* the raw progress value: non-zero shows the button */
    SetVisible(0x725, D != 0);
    SetVisible(0x726, D != 0);
    SetVisible(0x728, true);
    SetVisible(0x732, true);
    SetVisible(0x745, C >= 1);
    SetVisible(0x746, C >= 1);
    SetVisible(0x729, C >= 1);
    SetVisible(0x747, C >= 2);
    SetVisible(0x72A, C >= 2);
    SetVisible(0x748, C >= 3);
    SetVisible(0x72B, C >= 3);
    SetVisible(0x749, C >= 4);
    SetVisible(0x72C, C >= 4);
    SetVisible(0x737, B >= 1);
    SetVisible(0x733, B >= 1);
    SetVisible(0x738, B >= 2);
    SetVisible(0x734, B >= 2);
    SetVisible(0x739, B >= 3);
    SetVisible(0x735, B >= 3);
    SetVisible(0x73A, B >= 4);
    SetVisible(0x736, B >= 4);
    SetVisible(0x73F, D >= 1);
    SetVisible(0x72E, D >= 1);
    SetVisible(0x740, D >= 2);
    SetVisible(0x741, D >= 2);
    SetVisible(0x742, D >= 2);
    SetVisible(0x72F, D >= 2);
    SetVisible(0x743, D >= 3);
    SetVisible(0x730, D >= 3);
    SetVisible(0x744, D >= 4);
    SetVisible(0x731, D >= 4);
    engine::IGuiEngine::Current()->ResetRadioGroup(MD2C_DLG, MD2C_CTRL_LEVEL1);
    engine::IGuiEngine::Current()->SelectControl(MD2C_DLG, ::game::CGameSettings::ChosenAILevel() != 0 ? MD2C_CTRL_LEVEL1 : MD2C_CTRL_LEVEL0, true);
}

/* 0x4D7980: Esc (key 0xB) sends the back event; the campaign events push a state with the mission in the high word of the
   parameter (param = wParam << 16 | campaign). Back does not save the AI level (the original's 0x232F path). */
bool CStateMD2Campaigns::HandleEvent(const CEvn_Event *ev)
{
    switch (ev->type) {
    case EV_KEY_B: /* Esc */
        if ((ev->wParam & 0xFFFF) != VK_ESC)
            return false;
        S4R_SendCommand(MD2C_CMD_BACK);
        return true;
    case MD2C_EV_CAMPAIGN_11: { /* 0x231F: campaign 0x11, pushed at the end of the list */
        SaveAILevelIfChanged();
        int param = (int)((ev->wParam << 16) | MD2C_CAMPAIGN_11);
        PushBackState(&game::states::addons::CStateMD2Briefing::Create, param);
        break;
    }
    case MD2C_EV_CAMPAIGN_12: { /* 0x2320: campaign 0x12, pushed after the current state */
        SaveAILevelIfChanged();
        int param = (int)((ev->wParam << 16) | MD2C_CAMPAIGN_12);
        CGameStateHandler::PushState(&game::states::addons::CStateMD2Briefing::Create, param);
        break;
    }
    case MD2C_EV_CAMPAIGN_13: { /* 0x232C: campaign 0x13 */
        SaveAILevelIfChanged();
        int param = (int)((ev->wParam << 16) | MD2C_CAMPAIGN_13);
        CGameStateHandler::PushState(&game::states::addons::CStateMD2Briefing::Create, param);
        break;
    }
    case MD2C_EV_CAMPAIGN_14: { /* 0x232D: campaign 0x14, the original pushes it inline (PushStateInlined) */
        SaveAILevelIfChanged();
        int param = (int)((ev->wParam << 16) | MD2C_CAMPAIGN_14);
        CGameStateHandler::PushStateInlined(&game::states::addons::CStateMD2Briefing::Create, param);
        break;
    }
    case MD2C_CMD_BACK: /* 0x232F: back to the main menu's screens */
        engine::IGuiEngine::Current()->CloseDialog(MD2C_DLG);
        ::addons::CMissionCD2::Current()->ShowMainScreen(MD2C_DLG, (int)(uintptr_t)MD2C_MAIN_SCREEN_PROC);
        PushBackState(STATE_MAIN_MENU, 0);
        break;
    default:
        return false;
    }
    g_stateListChanged = 1;
    return true;
}

/* 0x544550: dialog 0 of the Mission CD 2 start screens. Open (0): InitButtons. Hover (1): the sound by bit 16 of param.
   Click (3): the sound 2 (for the controls 0x720..0x736), then the table: the AI level (0x720, 0x721 set ChosenAILevel()),
   the back event 0x232F (0x722), and the mission events (see kMd2ClickEvents). Tooltips (8, 9): the text of param, or the
   empty text for -1. Handled events return true. */
bool CC_CDECL CStateMD2Campaigns::DialogProc(int event, int ctrl, int param)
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
        unsigned index = (unsigned)(ctrl & 0xFFFF) - MD2C_CTRL_CLICK_BASE;
        if (index >= MD2C_CLICK_COUNT)
            break;
        S4R_GuiSound(2);
        if (index == 0) {
            ::game::CGameSettings::ChosenAILevel() = 0;
        } else if (index == 1) {
            ::game::CGameSettings::ChosenAILevel() = 1;
        } else {
            S4R_SendCommand(kMd2ClickEvents[index].type, kMd2ClickEvents[index].wParam, 0);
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
void CC_CDECL S4R_CStateMD2Campaigns_InitButtons() { CStateMD2Campaigns::InitButtons(); }
bool CC_THISCALL S4R_CStateMD2Campaigns_HandleEvent(CStateMD2Campaigns *self, const CEvn_Event *ev) { return self->CStateMD2Campaigns::HandleEvent(ev); }
bool CC_THISCALL S4R_CStateMD2Campaigns_Run(CStateMD2Campaigns *self) { return self->CStateMD2Campaigns::Run(); }
CStateMD2Campaigns *CC_THISCALL S4R_CStateMD2Campaigns_ctor(CStateMD2Campaigns *self, int unused) { return new (self) CStateMD2Campaigns(unused); }
void CC_THISCALL S4R_CStateMD2Campaigns_dtor(CStateMD2Campaigns *self) { self->CStateMD2Campaigns::~CStateMD2Campaigns(); }
CStateMD2Campaigns *CC_THISCALL S4R_CStateMD2Campaigns_DeletingDtor(CStateMD2Campaigns *self, int flags)
{
    self->CStateMD2Campaigns::~CStateMD2Campaigns();
    if (flags & 1)
        operator delete(self);
    return self;
}
void CC_THISCALL S4R_CStateMD2Campaigns_Open(CStateMD2Campaigns *self) { self->CStateMD2Campaigns::Open(); }
