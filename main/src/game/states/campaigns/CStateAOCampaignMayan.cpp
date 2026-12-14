/**
 * @file CStateAOCampaignMayan.cpp
 * @brief CStateAOCampaignMayan (0x4BECB0-0x4BEFE0, vtable 0x5D8418)
 * @details
 *   the Mayan campaign screen (dialog 3, procedure 0x530460): 4 missions (0x1F4B), back and Esc 0x1F4C, campaign 0xD. Opened from the Add-On menu's command 0x1F44 (PushState). Checked: the third icon gives the same screenshot as the original; the mission and the Esc paths not run.
 */

/*
 * CStateAOCampaignMayan.cpp - CStateAOCampaignMayan, the Add-On's Mayan campaign screen (dialog 3 of the add-on start
 * screens). Factory 0x4BECB0, ctor 0x4BED10, deleting dtor 0x4BEDA0, dtor 0x4BEDC0, Run 0x4BEF70, HandleEvent 0x4BEE10,
 * Open 0x4BEFE0, InitTexts 0x530380, DialogProc 0x530460 (all original addresses). The shared code is in
 * AOCampaignCommon.cpp.
 */
#include "s4.h"
#include "addons/CAddOn.hpp"
#include "engine/IGuiEngine.hpp"
#include "engine/IEventEngine.hpp"
#include "game/states/CGameState.hpp"
#include "game/states/campaigns/AOCampaignCommon.hpp"
#include "game/states/campaigns/CStateAOCampaignMayan.hpp"
#include "game/states/campaigns/ButtonText.hpp"
#include "game/states/campaigns/ButtonEnable.hpp"
#include "game/states/campaigns/ScreenLayout.hpp"

using engine::CEvn_Event;
using ::game::states::CGameState;
using ::game::states::addons::CStateAOCampaignMayan;
namespace aocampaign = ::game::states::addons::aocampaign;

#define AOMAYAN_DIALOG          3       /* dialog of the screen (the add-on start screen 3) */
#define AOMAYAN_PROC            ((GuiDialogProc)&CStateAOCampaignMayan::DialogProc) /* 0x530460 */
#define AOMAYAN_MENU_ID         0x13    /* g_aoCampaignMenu while this screen is open */
#define AOMAYAN_CAMPAIGN        0x0D    /* the campaign: its progress (GetCampaignProgress) and the briefing's param */
#define CMD_AOMAYAN_MISSION     0x1F4B  /* wParam = the mission 0..3 */
#define CMD_AOMAYAN_BACK        0x1F4C  /* back to the Add-On campaigns menu; Esc sends it too */
#define AOMAYAN_TEXT_TITLE      0x72
#define AOMAYAN_CTRL_TITLE      0x2D
#define AOMAYAN_CTRL_FIRST      0x21    /* click table: 0x21 = back, 0x22..0x25 = missions 0..3 */
#define g_aoMayanRenderInit     GAME_VAR(uint8_t, 0x007B438C) /* bit 0: the last render time is set */
#define g_aoMayanLastRender     GAME_VAR(DWORD, 0x007B4390)
#define g_aoMayanProgress       GAME_VAR(int, 0x007B4528)     /* GetCampaignProgress(AOMAYAN_CAMPAIGN) when the screen opens */

static const aocampaign::ButtonText kMayanTexts[] = {
    {0x22, 0x23},
    {0x23, 0x25},
    {0x24, 0x27},
    {0x25, 0x29},
};
static const aocampaign::ButtonEnable kMayanEnables[] = {
    {0x23, 1}, /* mission 1 needs progress 1 */
    {0x24, 2},
    {0x25, 3},
};
static const uint8_t kMayanClickActions[] = {
    AO_ACTION_BACK, /* 0x21 */
    0, 1, 2, 3,     /* 0x22..0x25 */
};
static const aocampaign::ScreenLayout kMayanLayout = {
    AOMAYAN_DIALOG,
    AOMAYAN_CTRL_TITLE, AOMAYAN_TEXT_TITLE,
    kMayanTexts, 4,
    kMayanEnables, 3,
    AOMAYAN_CTRL_FIRST, kMayanClickActions, 5,
    CMD_AOMAYAN_BACK, CMD_AOMAYAN_MISSION, CMD_AOMAYAN_BACK,
    AOMAYAN_CAMPAIGN,
    false,
};

namespace game::states::addons {

/* 0x4BECB0 (the factory) */
CGameState *CC_CDECL CStateAOCampaignMayan::Create(int unused) { return new CStateAOCampaignMayan(unused); }

/* 0x4BED10: the start screen 3 is shown, the progress is read, the dialog is opened */
CStateAOCampaignMayan::CStateAOCampaignMayan(int)
{
    *(void **)this = (void *)0x005D8418;
    g_aoMayanProgress = aocampaign::EnterScreen(AOMAYAN_DIALOG, AOMAYAN_PROC, AOMAYAN_MENU_ID, AOMAYAN_CAMPAIGN);
    Open();
}

/* 0x4BEDC0: the dialog is closed */
CStateAOCampaignMayan::~CStateAOCampaignMayan() { aocampaign::CloseScreen(AOMAYAN_DIALOG); }

/* 0x4BEFE0 */
void CStateAOCampaignMayan::Open() { aocampaign::OpenScreen(AOMAYAN_DIALOG, AOMAYAN_PROC); }

/* 0x4BEF70: a frame at most every 30 ms */
bool CStateAOCampaignMayan::Run() { return aocampaign::RunFrame(g_aoMayanRenderInit, g_aoMayanLastRender); }

/* 0x4BEE10: 0x1F4B pushes the briefing of the mission wParam, 0x1F4C the Add-On campaigns menu; Esc sends 0x1F4C */
bool CStateAOCampaignMayan::HandleEvent(const CEvn_Event *ev) { return aocampaign::HandleEvent(ev, kMayanLayout); }

/* 0x530380: the title, the mission texts and the enabled mission buttons */
void CStateAOCampaignMayan::InitTexts() { aocampaign::InitTexts(kMayanLayout, g_aoMayanProgress); }

/* 0x530460: dialog 3 of the add-on start screens */
bool CC_CDECL CStateAOCampaignMayan::DialogProc(int event, int ctrl, int param)
{
    return aocampaign::DialogProc(event, ctrl, param, kMayanLayout, g_aoMayanProgress);
}

}

/* hook entry points: qualified calls with `this` in ECX, see CGameState.hpp */
bool CC_THISCALL S4R_CStateAOCampaignMayan_Run(CStateAOCampaignMayan *self) { return self->CStateAOCampaignMayan::Run(); }
bool CC_THISCALL S4R_CStateAOCampaignMayan_HandleEvent(CStateAOCampaignMayan *self, const CEvn_Event *ev) { return self->CStateAOCampaignMayan::HandleEvent(ev); }
CStateAOCampaignMayan *CC_THISCALL S4R_CStateAOCampaignMayan_ctor(CStateAOCampaignMayan *self, int unused) { return new (self) CStateAOCampaignMayan(unused); }
CStateAOCampaignMayan *CC_THISCALL S4R_CStateAOCampaignMayan_DeletingDtor(CStateAOCampaignMayan *self, int flags)
{
    self->CStateAOCampaignMayan::~CStateAOCampaignMayan();
    if (flags & 1)
        operator delete(self);
    return self;
}
void CC_THISCALL S4R_CStateAOCampaignMayan_dtor(CStateAOCampaignMayan *self) { self->CStateAOCampaignMayan::~CStateAOCampaignMayan(); }
void CC_THISCALL S4R_CStateAOCampaignMayan_Open(CStateAOCampaignMayan *self) { self->CStateAOCampaignMayan::Open(); }
void CC_CDECL S4R_CStateAOCampaignMayan_InitTexts() { CStateAOCampaignMayan::InitTexts(); }
