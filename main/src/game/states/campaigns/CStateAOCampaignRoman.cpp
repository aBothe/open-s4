/**
 * @file CStateAOCampaignRoman.cpp
 * @brief CStateAOCampaignRoman (0x4BF080-0x4BF3B0, vtable 0x5D84FC)
 * @details
 *   the Roman campaign screen (dialog 1, procedure 0x530900): factory, ctor, dtor, Run, HandleEvent, Open, InitTexts, DialogProc; 4 missions (0x1F49), back and Esc 0x1F4A, campaign 0xB. Checked in game against the original: the screen (same screenshot), mission 1 (same briefing), Esc back to the campaigns menu (same screenshot).
 */

/*
 * CStateAOCampaignRoman.cpp - CStateAOCampaignRoman, the Add-On's Roman campaign screen (dialog 1 of the add-on start
 * screens). Factory 0x4BF080, ctor 0x4BF0E0, deleting dtor 0x4BF170, dtor 0x4BF190, Run 0x4BF340, HandleEvent 0x4BF1E0,
 * Open 0x4BF3B0, InitTexts 0x530820, DialogProc 0x530900 (all original addresses). The shared code is in
 * AOCampaignCommon.cpp.
 */
#include "s4.h"
#include "addons/CAddOn.hpp"
#include "engine/IGuiEngine.hpp"
#include "engine/IEventEngine.hpp"
#include "game/states/CGameState.hpp"
#include "game/states/campaigns/AOCampaignCommon.hpp"
#include "game/states/campaigns/CStateAOCampaignRoman.hpp"
#include "game/states/campaigns/ButtonText.hpp"
#include "game/states/campaigns/ButtonEnable.hpp"
#include "game/states/campaigns/ScreenLayout.hpp"

using engine::CEvn_Event;
using ::game::states::CGameState;
using ::game::states::addons::CStateAOCampaignRoman;
namespace aocampaign = ::game::states::addons::aocampaign;

#define AOROMAN_DIALOG          1       /* dialog of the screen (the add-on start screen 1) */
#define AOROMAN_PROC            ((GuiDialogProc)&CStateAOCampaignRoman::DialogProc) /* 0x530900 */
#define AOROMAN_MENU_ID         0x12    /* g_aoCampaignMenu while this screen is open */
#define AOROMAN_CAMPAIGN        0x0B    /* the campaign: its progress (GetCampaignProgress) and the briefing's param */
#define CMD_AOROMAN_MISSION     0x1F49  /* wParam = the mission 0..3 */
#define CMD_AOROMAN_BACK        0x1F4A  /* back to the Add-On campaigns menu; Esc sends it too */
#define AOROMAN_TEXT_TITLE      0x77
#define AOROMAN_CTRL_TITLE      0x3A
#define AOROMAN_CTRL_FIRST      0x2E    /* click table: 0x2E = back, 0x2F..0x32 = missions 0..3 */
#define g_aoRomanRenderInit     GAME_VAR(uint8_t, 0x007B439A) /* bit 0: the last render time is set */
#define g_aoRomanLastRender     GAME_VAR(DWORD, 0x007B4394)
#define g_aoRomanProgress       GAME_VAR(int, 0x007B4520)     /* GetCampaignProgress(AOROMAN_CAMPAIGN) when the screen opens */

static const aocampaign::ButtonText kRomanTexts[] = {
    {0x2F, 0x3B},
    {0x30, 0x3D},
    {0x31, 0x3F},
    {0x32, 0x41},
};
static const aocampaign::ButtonEnable kRomanEnables[] = {
    {0x30, 1}, /* mission 1 needs progress 1 */
    {0x31, 2},
    {0x32, 3},
};
static const uint8_t kRomanClickActions[] = {
    AO_ACTION_BACK, /* 0x2E */
    0, 1, 2, 3,     /* 0x2F..0x32 */
};
static const aocampaign::ScreenLayout kRomanLayout = {
    AOROMAN_DIALOG,
    AOROMAN_CTRL_TITLE, AOROMAN_TEXT_TITLE,
    kRomanTexts, 4,
    kRomanEnables, 3,
    AOROMAN_CTRL_FIRST, kRomanClickActions, 5,
    CMD_AOROMAN_BACK, CMD_AOROMAN_MISSION, CMD_AOROMAN_BACK,
    AOROMAN_CAMPAIGN,
    false,
};

namespace game::states::addons {

/* 0x4BF080 (the factory) */
CGameState *CC_CDECL CStateAOCampaignRoman::Create(int unused) { return new CStateAOCampaignRoman(unused); }

/* 0x4BF0E0: the start screen 1 is shown, the progress is read, the dialog is opened */
CStateAOCampaignRoman::CStateAOCampaignRoman(int)
{
    *(void **)this = (void *)0x005D84FC;
    g_aoRomanProgress = aocampaign::EnterScreen(AOROMAN_DIALOG, AOROMAN_PROC, AOROMAN_MENU_ID, AOROMAN_CAMPAIGN);
    Open();
}

/* 0x4BF190: the dialog is closed */
CStateAOCampaignRoman::~CStateAOCampaignRoman() { aocampaign::CloseScreen(AOROMAN_DIALOG); }

/* 0x4BF3B0 */
void CStateAOCampaignRoman::Open() { aocampaign::OpenScreen(AOROMAN_DIALOG, AOROMAN_PROC); }

/* 0x4BF340: a frame at most every 30 ms */
bool CStateAOCampaignRoman::Run() { return aocampaign::RunFrame(g_aoRomanRenderInit, g_aoRomanLastRender); }

/* 0x4BF1E0: 0x1F49 pushes the briefing of the mission wParam, 0x1F4A the Add-On campaigns menu; Esc sends 0x1F4A */
bool CStateAOCampaignRoman::HandleEvent(const CEvn_Event *ev) { return aocampaign::HandleEvent(ev, kRomanLayout); }

/* 0x530820: the title, the mission texts and the enabled mission buttons */
void CStateAOCampaignRoman::InitTexts() { aocampaign::InitTexts(kRomanLayout, g_aoRomanProgress); }

/* 0x530900: dialog 1 of the add-on start screens */
bool CC_CDECL CStateAOCampaignRoman::DialogProc(int event, int ctrl, int param)
{
    return aocampaign::DialogProc(event, ctrl, param, kRomanLayout, g_aoRomanProgress);
}

}

/* hook entry points: qualified calls with `this` in ECX, see CGameState.hpp */
bool CC_THISCALL S4R_CStateAOCampaignRoman_Run(CStateAOCampaignRoman *self) { return self->CStateAOCampaignRoman::Run(); }
bool CC_THISCALL S4R_CStateAOCampaignRoman_HandleEvent(CStateAOCampaignRoman *self, const CEvn_Event *ev) { return self->CStateAOCampaignRoman::HandleEvent(ev); }
CStateAOCampaignRoman *CC_THISCALL S4R_CStateAOCampaignRoman_ctor(CStateAOCampaignRoman *self, int unused) { return new (self) CStateAOCampaignRoman(unused); }
CStateAOCampaignRoman *CC_THISCALL S4R_CStateAOCampaignRoman_DeletingDtor(CStateAOCampaignRoman *self, int flags)
{
    self->CStateAOCampaignRoman::~CStateAOCampaignRoman();
    if (flags & 1)
        operator delete(self);
    return self;
}
void CC_THISCALL S4R_CStateAOCampaignRoman_dtor(CStateAOCampaignRoman *self) { self->CStateAOCampaignRoman::~CStateAOCampaignRoman(); }
void CC_THISCALL S4R_CStateAOCampaignRoman_Open(CStateAOCampaignRoman *self) { self->CStateAOCampaignRoman::Open(); }
void CC_CDECL S4R_CStateAOCampaignRoman_InitTexts() { CStateAOCampaignRoman::InitTexts(); }
