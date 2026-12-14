/**
 * @file CStateAOCampaignBonus.cpp
 * @brief CStateAOCampaignBonus (0x4BE8E0-0x4BEC10, vtable 0x5D8334)
 * @details
 *   the Bonus campaign screen (dialog 6, procedure 0x5300B0): one mission (0x1F53), back 0x1F54. No code in the binary pushes its factory 0x4BE8E0: the screen is unreachable in the original. Written from the listing, not run.
 */

/*
 * CStateAOCampaignBonus.cpp - CStateAOCampaignBonus, the Add-On's bonus campaign screen (dialog 6 of the add-on start
 * screens). Factory 0x4BE8E0, ctor 0x4BE940, deleting dtor 0x4BE9D0, dtor 0x4BE9F0, Run 0x4BEBA0, HandleEvent 0x4BEA40,
 * Open 0x4BEC10, InitTexts 0x530060, DialogProc 0x5300B0 (all original addresses). The shared code is in
 * AOCampaignCommon.cpp.
 */
#include "s4.h"
#include "addons/CAddOn.hpp"
#include "engine/IGuiEngine.hpp"
#include "engine/IEventEngine.hpp"
#include "game/states/CGameState.hpp"
#include "game/states/campaigns/AOCampaignCommon.hpp"
#include "game/states/campaigns/CStateAOCampaignBonus.hpp"
#include "game/states/campaigns/ButtonText.hpp"
#include "game/states/campaigns/ScreenLayout.hpp"

using engine::CEvn_Event;
using ::game::states::CGameState;
using ::game::states::addons::CStateAOCampaignBonus;
namespace aocampaign = ::game::states::addons::aocampaign;

#define AOBONUS_DIALOG          6       /* dialog of the screen (the add-on start screen 6) */
#define AOBONUS_PROC            ((GuiDialogProc)&CStateAOCampaignBonus::DialogProc) /* 0x5300B0 */
#define AOBONUS_MENU_ID         0x17    /* g_aoCampaignMenu while this screen is open */
#define AOBONUS_CAMPAIGN        0x10    /* the campaign: its progress (GetCampaignProgress) and the briefing's param */
#define CMD_AOBONUS_ESC         0x1F4A  /* Esc sends it; HandleEvent has no case for it (see the bug note below) */
#define CMD_AOBONUS_MISSION     0x1F53  /* wParam = the mission (the one button sends 1) */
#define CMD_AOBONUS_BACK        0x1F54  /* back to the Add-On campaigns menu */
#define AOBONUS_TEXT_TITLE      0x70    /* the title text (control 0x19) */
#define AOBONUS_TEXT_MISSION    0x1A    /* the mission button text (control 0x17) */
#define AOBONUS_CTRL_TITLE      0x19
#define AOBONUS_CTRL_FIRST      0x17    /* click table: 0x17 = the mission, 0x18 = back */
#define AOBONUS_MISSION_INDEX   1
#define g_aoBonusRenderInit     GAME_VAR(uint8_t, 0x007B4388) /* bit 0: the last render time is set */
#define g_aoBonusLastRender     GAME_VAR(DWORD, 0x007B4384)
#define g_aoBonusProgress       GAME_VAR(int, 0x007B4534)     /* GetCampaignProgress(AOBONUS_CAMPAIGN) when the screen opens */

static const aocampaign::ButtonText kBonusTexts[] = {
    {0x17, AOBONUS_TEXT_MISSION},
};
static const uint8_t kBonusClickActions[] = {
    AOBONUS_MISSION_INDEX, /* 0x17 */
    AO_ACTION_BACK,        /* 0x18 */
};
static const aocampaign::ScreenLayout kBonusLayout = {
    AOBONUS_DIALOG,
    AOBONUS_CTRL_TITLE, AOBONUS_TEXT_TITLE,
    kBonusTexts, 1,
    nullptr, 0,                 /* no mission button depends on the progress */
    AOBONUS_CTRL_FIRST, kBonusClickActions, 2,
    CMD_AOBONUS_ESC, CMD_AOBONUS_MISSION, CMD_AOBONUS_BACK,
    AOBONUS_CAMPAIGN,
    false,
};

namespace game::states::addons {

/* 0x4BE8E0 (the factory: a 4-byte object, the ctor with the param) */
CGameState *CC_CDECL CStateAOCampaignBonus::Create(int unused) { return new CStateAOCampaignBonus(unused); }

/* 0x4BE940: the add-on's start screen 6 is shown (through the add-on object), the progress is read, the dialog is opened.
 * The game's vtable 0x5D8334 replaces the compiled one (the game's dynamic_cast reads the RTTI at vptr[-1]). */
CStateAOCampaignBonus::CStateAOCampaignBonus(int)
{
    *(void **)this = (void *)0x005D8334;
    g_aoBonusProgress = aocampaign::EnterScreen(AOBONUS_DIALOG, AOBONUS_PROC, AOBONUS_MENU_ID, AOBONUS_CAMPAIGN);
    Open();
}

/* 0x4BE9F0: the dialog is closed; the base class's vtable is written afterwards, as the compiler writes it */
CStateAOCampaignBonus::~CStateAOCampaignBonus() { aocampaign::CloseScreen(AOBONUS_DIALOG); }

/* 0x4BEC10 */
void CStateAOCampaignBonus::Open() { aocampaign::OpenScreen(AOBONUS_DIALOG, AOBONUS_PROC); }

/* 0x4BEBA0: a frame at most every 30 ms */
bool CStateAOCampaignBonus::Run() { return aocampaign::RunFrame(g_aoBonusRenderInit, g_aoBonusLastRender); }

/* 0x4BEA40: 0x1F53 pushes the briefing of mission 1, 0x1F54 the Add-On campaigns menu. Esc sends 0x1F4A, which is
 * not one of the cases above: the key is not handled by this screen (bug of the original kept, see BUGS.md). */
bool CStateAOCampaignBonus::HandleEvent(const CEvn_Event *ev)
{
    /* bug of the original kept: Esc sends 0x1F4A (the other five screens send their back command, which they handle),
     * but this HandleEvent has no case for 0x1F4A: its cases are 0x1F53 (mission) and 0x1F54 (back). How the state
     * handler treats an unhandled command here is not checked. */
    return aocampaign::HandleEvent(ev, kBonusLayout);
}

/* 0x530060: the title and the button text (nothing without a text manager) */
void CStateAOCampaignBonus::InitTexts() { aocampaign::InitTexts(kBonusLayout, g_aoBonusProgress); }

/* 0x5300B0: dialog 6 of the add-on start screens */
bool CC_CDECL CStateAOCampaignBonus::DialogProc(int event, int ctrl, int param)
{
    return aocampaign::DialogProc(event, ctrl, param, kBonusLayout, g_aoBonusProgress);
}

}

/* hook entry points: qualified calls with `this` in ECX, see CGameState.hpp */
bool CC_THISCALL S4R_CStateAOCampaignBonus_Run(CStateAOCampaignBonus *self) { return self->CStateAOCampaignBonus::Run(); }
bool CC_THISCALL S4R_CStateAOCampaignBonus_HandleEvent(CStateAOCampaignBonus *self, const CEvn_Event *ev) { return self->CStateAOCampaignBonus::HandleEvent(ev); }
CStateAOCampaignBonus *CC_THISCALL S4R_CStateAOCampaignBonus_ctor(CStateAOCampaignBonus *self, int unused) { return new (self) CStateAOCampaignBonus(unused); }
CStateAOCampaignBonus *CC_THISCALL S4R_CStateAOCampaignBonus_DeletingDtor(CStateAOCampaignBonus *self, int flags)
{
    self->CStateAOCampaignBonus::~CStateAOCampaignBonus();
    if (flags & 1)
        operator delete(self);
    return self;
}
void CC_THISCALL S4R_CStateAOCampaignBonus_dtor(CStateAOCampaignBonus *self) { self->CStateAOCampaignBonus::~CStateAOCampaignBonus(); }
void CC_THISCALL S4R_CStateAOCampaignBonus_Open(CStateAOCampaignBonus *self) { self->CStateAOCampaignBonus::Open(); }
void CC_CDECL S4R_CStateAOCampaignBonus_InitTexts() { CStateAOCampaignBonus::InitTexts(); }
