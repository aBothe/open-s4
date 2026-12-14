/**
 * @file CStateAOCampaignsSettle.cpp
 * @brief CStateAOCampaignsSettle (0x4BFA40-0x4BFD70, vtable 0x5D86C4)
 * @details
 *   the Settle campaign screen (dialog 4, procedure 0x531360): missions 0x4D..0x50 (0x1F47), back 0x51 (0x1F52, also Esc), campaign 0xE; pushed inline from the menu's command 0x1F51. Not reached on this machine (no icon of the menu sends it). Written from the listing, not run.
 */

/*
 * CStateAOCampaignsSettle.cpp - CStateAOCampaignsSettle, the Add-On's Settle campaign screen (dialog 4 of the add-on
 * start screens). Factory 0x4BFA40, ctor 0x4BFAA0, deleting dtor 0x4BFB30, dtor 0x4BFB50, Run 0x4BFD00, HandleEvent
 * 0x4BFBA0, Open 0x4BFD70, InitTexts 0x531280, DialogProc 0x531360 (all original addresses). The shared code is in
 * AOCampaignCommon.cpp.
 */
#include "s4.h"
#include "addons/CAddOn.hpp"
#include "engine/IGuiEngine.hpp"
#include "engine/IEventEngine.hpp"
#include "game/states/CGameState.hpp"
#include "game/states/campaigns/AOCampaignCommon.hpp"
#include "game/states/campaigns/CStateAOCampaignsSettle.hpp"
#include "game/states/campaigns/ButtonText.hpp"
#include "game/states/campaigns/ButtonEnable.hpp"
#include "game/states/campaigns/ScreenLayout.hpp"

using engine::CEvn_Event;
using ::game::states::CGameState;
using ::game::states::addons::CStateAOCampaignsSettle;
namespace aocampaign = ::game::states::addons::aocampaign;

#define AOSETTLE_DIALOG         4       /* dialog of the screen (the add-on start screen 4) */
#define AOSETTLE_PROC           ((GuiDialogProc)&CStateAOCampaignsSettle::DialogProc) /* 0x531360 */
#define AOSETTLE_MENU_ID        0x16    /* g_aoCampaignMenu while this screen is open */
#define AOSETTLE_CAMPAIGN       0x0E    /* the campaign: its progress (GetCampaignProgress) and the briefing's param */
#define CMD_AOSETTLE_MISSION    0x1F47  /* wParam = the mission 0..3 */
#define CMD_AOSETTLE_BACK       0x1F52  /* back to the Add-On campaigns menu; Esc sends it too */
#define AOSETTLE_TEXT_TITLE     0x79
#define AOSETTLE_CTRL_TITLE     0x59
#define AOSETTLE_CTRL_FIRST     0x4D    /* click table: 0x4D..0x50 = missions 0..3, 0x51 = back */
#define g_aoSettleRenderInit    GAME_VAR(uint8_t, 0x007B43AE) /* bit 0: the last render time is set */
#define g_aoSettleLastRender    GAME_VAR(DWORD, 0x007B43A8)
#define g_aoSettleProgress      GAME_VAR(int, 0x007B452C)     /* GetCampaignProgress(AOSETTLE_CAMPAIGN) when the screen opens */

static const aocampaign::ButtonText kSettleTexts[] = {
    {0x4D, 0x45},
    {0x4E, 0x47},
    {0x4F, 0x49},
    {0x50, 0x4B},
};
static const aocampaign::ButtonEnable kSettleEnables[] = {
    {0x4E, 1}, /* mission 1 needs progress 1 */
    {0x4F, 2},
    {0x50, 3},
};
static const uint8_t kSettleClickActions[] = {
    0, 1, 2, 3,     /* 0x4D..0x50 */
    AO_ACTION_BACK, /* 0x51 */
};
static const aocampaign::ScreenLayout kSettleLayout = {
    AOSETTLE_DIALOG,
    AOSETTLE_CTRL_TITLE, AOSETTLE_TEXT_TITLE,
    kSettleTexts, 4,
    kSettleEnables, 3,
    AOSETTLE_CTRL_FIRST, kSettleClickActions, 5,
    CMD_AOSETTLE_BACK, CMD_AOSETTLE_MISSION, CMD_AOSETTLE_BACK,
    AOSETTLE_CAMPAIGN,
    false,
};

namespace game::states::addons {

/* 0x4BFA40 (the factory) */
CGameState *CC_CDECL CStateAOCampaignsSettle::Create(int unused) { return new CStateAOCampaignsSettle(unused); }

/* 0x4BFAA0: the start screen 4 is shown, the progress is read, the dialog is opened */
CStateAOCampaignsSettle::CStateAOCampaignsSettle(int)
{
    *(void **)this = (void *)0x005D86C4;
    g_aoSettleProgress = aocampaign::EnterScreen(AOSETTLE_DIALOG, AOSETTLE_PROC, AOSETTLE_MENU_ID, AOSETTLE_CAMPAIGN);
    Open();
}

/* 0x4BFB50: the dialog is closed */
CStateAOCampaignsSettle::~CStateAOCampaignsSettle() { aocampaign::CloseScreen(AOSETTLE_DIALOG); }

/* 0x4BFD70 */
void CStateAOCampaignsSettle::Open() { aocampaign::OpenScreen(AOSETTLE_DIALOG, AOSETTLE_PROC); }

/* 0x4BFD00: a frame at most every 30 ms */
bool CStateAOCampaignsSettle::Run() { return aocampaign::RunFrame(g_aoSettleRenderInit, g_aoSettleLastRender); }

/* 0x4BFBA0: 0x1F47 pushes the briefing of the mission wParam, 0x1F52 the Add-On campaigns menu; Esc sends 0x1F52 */
bool CStateAOCampaignsSettle::HandleEvent(const CEvn_Event *ev) { return aocampaign::HandleEvent(ev, kSettleLayout); }

/* 0x531280: the title, the mission texts and the enabled mission buttons */
void CStateAOCampaignsSettle::InitTexts() { aocampaign::InitTexts(kSettleLayout, g_aoSettleProgress); }

/* 0x531360: dialog 4 of the add-on start screens */
bool CC_CDECL CStateAOCampaignsSettle::DialogProc(int event, int ctrl, int param)
{
    return aocampaign::DialogProc(event, ctrl, param, kSettleLayout, g_aoSettleProgress);
}

}

/* hook entry points: qualified calls with `this` in ECX, see CGameState.hpp */
bool CC_THISCALL S4R_CStateAOCampaignsSettle_Run(CStateAOCampaignsSettle *self) { return self->CStateAOCampaignsSettle::Run(); }
bool CC_THISCALL S4R_CStateAOCampaignsSettle_HandleEvent(CStateAOCampaignsSettle *self, const CEvn_Event *ev) { return self->CStateAOCampaignsSettle::HandleEvent(ev); }
CStateAOCampaignsSettle *CC_THISCALL S4R_CStateAOCampaignsSettle_ctor(CStateAOCampaignsSettle *self, int unused) { return new (self) CStateAOCampaignsSettle(unused); }
CStateAOCampaignsSettle *CC_THISCALL S4R_CStateAOCampaignsSettle_DeletingDtor(CStateAOCampaignsSettle *self, int flags)
{
    self->CStateAOCampaignsSettle::~CStateAOCampaignsSettle();
    if (flags & 1)
        operator delete(self);
    return self;
}
void CC_THISCALL S4R_CStateAOCampaignsSettle_dtor(CStateAOCampaignsSettle *self) { self->CStateAOCampaignsSettle::~CStateAOCampaignsSettle(); }
void CC_THISCALL S4R_CStateAOCampaignsSettle_Open(CStateAOCampaignsSettle *self) { self->CStateAOCampaignsSettle::Open(); }
void CC_CDECL S4R_CStateAOCampaignsSettle_InitTexts() { CStateAOCampaignsSettle::InitTexts(); }
