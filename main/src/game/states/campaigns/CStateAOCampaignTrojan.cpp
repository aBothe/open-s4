/**
 * @file CStateAOCampaignTrojan.cpp
 * @brief CStateAOCampaignTrojan (0x4BFE10-0x4C01E0, vtable 0x5D87A8)
 * @details
 *   the Trojan campaign screen (dialog 5, procedure 0x531970): 12 missions (0x1F4F, wParam 0..11), back and Esc 0x1F50, campaign 0xF; mission 0 plays the intro video first when ShowVideos is 1. Checked: the first icon gives the same screenshot as the original; the missions, the video and the Esc path not run.
 */

/*
 * CStateAOCampaignTrojan.cpp - CStateAOCampaignTrojan, the Add-On's Trojan campaign screen (dialog 5 of the add-on start
 * screens). Factory 0x4BFE10, ctor 0x4BFE70, deleting dtor 0x4BFF00, dtor 0x4BFF20, Run 0x4C0170, HandleEvent 0x4BFF70,
 * Open 0x4C01E0, InitTexts 0x531720, DialogProc 0x531970 (all original addresses). The shared code is in
 * AOCampaignCommon.cpp.
 */
#include "s4.h"
#include "addons/CAddOn.hpp"
#include "engine/IGuiEngine.hpp"
#include "engine/IEventEngine.hpp"
#include "game/states/CGameState.hpp"
#include "game/states/campaigns/AOCampaignCommon.hpp"
#include "game/states/campaigns/CStateAOCampaignTrojan.hpp"
#include "game/states/campaigns/ButtonText.hpp"
#include "game/states/campaigns/ButtonEnable.hpp"
#include "game/states/campaigns/ScreenLayout.hpp"

using engine::CEvn_Event;
using ::game::states::CGameState;
using ::game::states::addons::CStateAOCampaignTrojan;
namespace aocampaign = ::game::states::addons::aocampaign;

#define AOTROJAN_DIALOG         5       /* dialog of the screen (the add-on start screen 5) */
#define AOTROJAN_PROC           ((GuiDialogProc)&CStateAOCampaignTrojan::DialogProc) /* 0x531970 */
#define AOTROJAN_MENU_ID        0x15    /* g_aoCampaignMenu while this screen is open */
#define AOTROJAN_CAMPAIGN       0x0F    /* the campaign: its progress (GetCampaignProgress) and the briefing's param */
#define CMD_AOTROJAN_MISSION    0x1F4F  /* wParam = the mission 0..11 */
#define CMD_AOTROJAN_BACK       0x1F50  /* back to the Add-On campaigns menu; Esc sends it too */
#define AOTROJAN_TEXT_TITLE     0x7B
#define AOTROJAN_CTRL_TITLE     0x6E
#define AOTROJAN_CTRL_FIRST     0x5A    /* click table: 0x5A = back, 0x5B..0x66 = missions 0..11 */
#define g_aoTrojanRenderInit    GAME_VAR(uint8_t, 0x007B43B0) /* bit 0: the last render time is set */
#define g_aoTrojanLastRender    GAME_VAR(DWORD, 0x007B43B4)
#define g_aoTrojanProgress      GAME_VAR(int, 0x007B4530)     /* GetCampaignProgress(AOTROJAN_CAMPAIGN) when the screen opens */

static const aocampaign::ButtonText kTrojanTexts[] = {
    {0x5B, 0x4D},
    {0x5C, 0x4F},
    {0x5D, 0x51},
    {0x5E, 0x53},
    {0x5F, 0x55},
    {0x60, 0x57},
    {0x61, 0x59},
    {0x62, 0x5B},
    {0x63, 0x5D},
    {0x64, 0x5F},
    {0x65, 0x61},
    {0x66, 0x63},
};
static const aocampaign::ButtonEnable kTrojanEnables[] = {
    {0x5C, 1}, /* mission i needs progress i, for i = 1..11 */
    {0x5D, 2},
    {0x5E, 3},
    {0x5F, 4},
    {0x60, 5},
    {0x61, 6},
    {0x62, 7},
    {0x63, 8},
    {0x64, 9},
    {0x65, 10},
    {0x66, 11},
};
static const uint8_t kTrojanClickActions[] = {
    AO_ACTION_BACK, /* 0x5A */
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, /* 0x5B..0x66 */
};
static const aocampaign::ScreenLayout kTrojanLayout = {
    AOTROJAN_DIALOG,
    AOTROJAN_CTRL_TITLE, AOTROJAN_TEXT_TITLE,
    kTrojanTexts, 12,
    kTrojanEnables, 11,
    AOTROJAN_CTRL_FIRST, kTrojanClickActions, 13,
    CMD_AOTROJAN_BACK, CMD_AOTROJAN_MISSION, CMD_AOTROJAN_BACK,
    AOTROJAN_CAMPAIGN,
    true,
};

namespace game::states::addons {

/* 0x4BFE10 (the factory) */
CGameState *CC_CDECL CStateAOCampaignTrojan::Create(int unused) { return new CStateAOCampaignTrojan(unused); }

/* 0x4BFE70: the start screen 5 is shown, the progress is read, the dialog is opened */
CStateAOCampaignTrojan::CStateAOCampaignTrojan(int)
{
    *(void **)this = (void *)0x005D87A8;
    g_aoTrojanProgress = aocampaign::EnterScreen(AOTROJAN_DIALOG, AOTROJAN_PROC, AOTROJAN_MENU_ID, AOTROJAN_CAMPAIGN);
    Open();
}

/* 0x4BFF20: the dialog is closed */
CStateAOCampaignTrojan::~CStateAOCampaignTrojan() { aocampaign::CloseScreen(AOTROJAN_DIALOG); }

/* 0x4C01E0 */
void CStateAOCampaignTrojan::Open() { aocampaign::OpenScreen(AOTROJAN_DIALOG, AOTROJAN_PROC); }

/* 0x4C0170: a frame at most every 30 ms */
bool CStateAOCampaignTrojan::Run() { return aocampaign::RunFrame(g_aoTrojanRenderInit, g_aoTrojanLastRender); }

/* 0x4BFF70: 0x1F4F pushes the briefing of the mission wParam (for mission 0 the intro video first, when the video
 * setting ShowVideos is 1: STATE_VIDEO with param 8), 0x1F50 the Add-On campaigns menu; Esc sends 0x1F50 */
bool CStateAOCampaignTrojan::HandleEvent(const CEvn_Event *ev) { return aocampaign::HandleEvent(ev, kTrojanLayout); }

/* 0x531720: the title, the mission texts and the enabled mission buttons */
void CStateAOCampaignTrojan::InitTexts() { aocampaign::InitTexts(kTrojanLayout, g_aoTrojanProgress); }

/* 0x531970: dialog 5 of the add-on start screens */
bool CC_CDECL CStateAOCampaignTrojan::DialogProc(int event, int ctrl, int param)
{
    return aocampaign::DialogProc(event, ctrl, param, kTrojanLayout, g_aoTrojanProgress);
}

}

/* hook entry points: qualified calls with `this` in ECX, see CGameState.hpp */
bool CC_THISCALL S4R_CStateAOCampaignTrojan_Run(CStateAOCampaignTrojan *self) { return self->CStateAOCampaignTrojan::Run(); }
bool CC_THISCALL S4R_CStateAOCampaignTrojan_HandleEvent(CStateAOCampaignTrojan *self, const CEvn_Event *ev) { return self->CStateAOCampaignTrojan::HandleEvent(ev); }
CStateAOCampaignTrojan *CC_THISCALL S4R_CStateAOCampaignTrojan_ctor(CStateAOCampaignTrojan *self, int unused) { return new (self) CStateAOCampaignTrojan(unused); }
CStateAOCampaignTrojan *CC_THISCALL S4R_CStateAOCampaignTrojan_DeletingDtor(CStateAOCampaignTrojan *self, int flags)
{
    self->CStateAOCampaignTrojan::~CStateAOCampaignTrojan();
    if (flags & 1)
        operator delete(self);
    return self;
}
void CC_THISCALL S4R_CStateAOCampaignTrojan_dtor(CStateAOCampaignTrojan *self) { self->CStateAOCampaignTrojan::~CStateAOCampaignTrojan(); }
void CC_THISCALL S4R_CStateAOCampaignTrojan_Open(CStateAOCampaignTrojan *self) { self->CStateAOCampaignTrojan::Open(); }
void CC_CDECL S4R_CStateAOCampaignTrojan_InitTexts() { CStateAOCampaignTrojan::InitTexts(); }
