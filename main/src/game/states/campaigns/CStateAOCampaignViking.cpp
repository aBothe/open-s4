/**
 * @file CStateAOCampaignViking.cpp
 * @brief CStateAOCampaignViking (0x4C02D0-0x4C0600, vtable 0x5D888C)
 * @details
 *   the Viking campaign screen (dialog 2, procedure 0x5321E0): 4 missions (0x1F4D), back and Esc 0x1F4E, campaign 0xC. Checked in game: the screen opens from the fourth icon (same screenshot as the original), mission 1 opens the briefing (same screenshot).
 */

/*
 * CStateAOCampaignViking.cpp - CStateAOCampaignViking, the Add-On's Viking campaign screen (dialog 2 of the add-on start
 * screens). Factory 0x4C02D0, ctor 0x4C0330, deleting dtor 0x4C03C0, dtor 0x4C03E0, Run 0x4C0590, HandleEvent 0x4C0430,
 * Open 0x4C0600, InitTexts 0x532100, DialogProc 0x5321E0 (all original addresses). The shared code is in
 * AOCampaignCommon.cpp.
 */
#include "s4.h"
#include "addons/CAddOn.hpp"
#include "engine/IGuiEngine.hpp"
#include "engine/IEventEngine.hpp"
#include "game/states/CGameState.hpp"
#include "game/states/campaigns/AOCampaignCommon.hpp"
#include "game/states/campaigns/CStateAOCampaignViking.hpp"
#include "game/states/campaigns/ButtonText.hpp"
#include "game/states/campaigns/ButtonEnable.hpp"
#include "game/states/campaigns/ScreenLayout.hpp"

using engine::CEvn_Event;
using ::game::states::CGameState;
using ::game::states::addons::CStateAOCampaignViking;
namespace aocampaign = ::game::states::addons::aocampaign;

#define AOVIKING_DIALOG         2       /* dialog of the screen (the add-on start screen 2) */
#define AOVIKING_PROC           ((GuiDialogProc)&CStateAOCampaignViking::DialogProc) /* 0x5321E0 */
#define AOVIKING_MENU_ID        0x14    /* g_aoCampaignMenu while this screen is open */
#define AOVIKING_CAMPAIGN       0x0C    /* the campaign: its progress (GetCampaignProgress) and the briefing's param */
#define CMD_AOVIKING_MISSION    0x1F4D  /* wParam = the mission 0..3 */
#define CMD_AOVIKING_BACK       0x1F4E  /* back to the Add-On campaigns menu; Esc sends it too */
#define AOVIKING_TEXT_TITLE     0x7D
#define AOVIKING_CTRL_TITLE     0x7B
#define AOVIKING_CTRL_FIRST     0x6F    /* click table: 0x6F = back, 0x70..0x73 = missions 0..3 */
#define g_aoVikingRenderInit    GAME_VAR(uint8_t, 0x007B43C0) /* bit 0: the last render time is set */
#define g_aoVikingLastRender    GAME_VAR(DWORD, 0x007B43BC)
#define g_aoVikingProgress      GAME_VAR(int, 0x007B4524)     /* GetCampaignProgress(AOVIKING_CAMPAIGN) when the screen opens */

static const aocampaign::ButtonText kVikingTexts[] = {
    {0x70, 0x65},
    {0x71, 0x67},
    {0x72, 0x69},
    {0x73, 0x6B},
};
static const aocampaign::ButtonEnable kVikingEnables[] = {
    {0x71, 1}, /* mission 1 needs progress 1 */
    {0x72, 2},
    {0x73, 3},
};
static const uint8_t kVikingClickActions[] = {
    AO_ACTION_BACK, /* 0x6F */
    0, 1, 2, 3,     /* 0x70..0x73 */
};
static const aocampaign::ScreenLayout kVikingLayout = {
    AOVIKING_DIALOG,
    AOVIKING_CTRL_TITLE, AOVIKING_TEXT_TITLE,
    kVikingTexts, 4,
    kVikingEnables, 3,
    AOVIKING_CTRL_FIRST, kVikingClickActions, 5,
    CMD_AOVIKING_BACK, CMD_AOVIKING_MISSION, CMD_AOVIKING_BACK,
    AOVIKING_CAMPAIGN,
    false,
};

namespace game::states::addons {

/* 0x4C02D0 (the factory) */
CGameState *CC_CDECL CStateAOCampaignViking::Create(int unused) { return new CStateAOCampaignViking(unused); }

/* 0x4C0330: the start screen 2 is shown, the progress is read, the dialog is opened */
CStateAOCampaignViking::CStateAOCampaignViking(int)
{
    *(void **)this = (void *)0x005D888C;
    g_aoVikingProgress = aocampaign::EnterScreen(AOVIKING_DIALOG, AOVIKING_PROC, AOVIKING_MENU_ID, AOVIKING_CAMPAIGN);
    Open();
}

/* 0x4C03E0: the dialog is closed */
CStateAOCampaignViking::~CStateAOCampaignViking() { aocampaign::CloseScreen(AOVIKING_DIALOG); }

/* 0x4C0600 */
void CStateAOCampaignViking::Open() { aocampaign::OpenScreen(AOVIKING_DIALOG, AOVIKING_PROC); }

/* 0x4C0590: a frame at most every 30 ms */
bool CStateAOCampaignViking::Run() { return aocampaign::RunFrame(g_aoVikingRenderInit, g_aoVikingLastRender); }

/* 0x4C0430: 0x1F4D pushes the briefing of the mission wParam, 0x1F4E the Add-On campaigns menu; Esc sends 0x1F4E */
bool CStateAOCampaignViking::HandleEvent(const CEvn_Event *ev) { return aocampaign::HandleEvent(ev, kVikingLayout); }

/* 0x532100: the title, the mission texts and the enabled mission buttons */
void CStateAOCampaignViking::InitTexts() { aocampaign::InitTexts(kVikingLayout, g_aoVikingProgress); }

/* 0x5321E0: dialog 2 of the add-on start screens */
bool CC_CDECL CStateAOCampaignViking::DialogProc(int event, int ctrl, int param)
{
    return aocampaign::DialogProc(event, ctrl, param, kVikingLayout, g_aoVikingProgress);
}

}

/* hook entry points: qualified calls with `this` in ECX, see CGameState.hpp */
bool CC_THISCALL S4R_CStateAOCampaignViking_Run(CStateAOCampaignViking *self) { return self->CStateAOCampaignViking::Run(); }
bool CC_THISCALL S4R_CStateAOCampaignViking_HandleEvent(CStateAOCampaignViking *self, const CEvn_Event *ev) { return self->CStateAOCampaignViking::HandleEvent(ev); }
CStateAOCampaignViking *CC_THISCALL S4R_CStateAOCampaignViking_ctor(CStateAOCampaignViking *self, int unused) { return new (self) CStateAOCampaignViking(unused); }
CStateAOCampaignViking *CC_THISCALL S4R_CStateAOCampaignViking_DeletingDtor(CStateAOCampaignViking *self, int flags)
{
    self->CStateAOCampaignViking::~CStateAOCampaignViking();
    if (flags & 1)
        operator delete(self);
    return self;
}
void CC_THISCALL S4R_CStateAOCampaignViking_dtor(CStateAOCampaignViking *self) { self->CStateAOCampaignViking::~CStateAOCampaignViking(); }
void CC_THISCALL S4R_CStateAOCampaignViking_Open(CStateAOCampaignViking *self) { self->CStateAOCampaignViking::Open(); }
void CC_CDECL S4R_CStateAOCampaignViking_InitTexts() { CStateAOCampaignViking::InitTexts(); }

/* 0x5325B0 (cdecl, no arguments; ret; eax = the scroller): the scroller at 0xA09D30 gets Init(8, 0x81, 8, 0x7C, 4): wrap control
   0x81 in dialog 8, shown control 0x7C in dialog 8, four lines visible. Guess of the owner (see the header). */
::game::CTextScroller *CC_CDECL CStateAOCampaignViking::InitScroller()
{
    return GAME_VAR(::game::CTextScroller, 0x00A09D30).Init(8, 0x81, 8, 0x7C, 4);
}

/* 0x5325B0: thunk to CStateAOCampaignViking::InitScroller (cdecl, no arguments; ret; eax = the scroller) */
::game::CTextScroller *CC_CDECL S4R_CStateAOCampaignViking_InitScroller()
{
    ::game::CTextScroller *const result = CStateAOCampaignViking::InitScroller();
    S4R_NO_TAIL_JUMP();
    return result;
}
