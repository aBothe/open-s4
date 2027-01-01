/**
 * @file CStateMDCampaignsEcoConflict.cpp
 * @brief CStateMDCampaignsEcoConflict (0x4DA2F0-0x4DA6B0, 0x546740-0x5468B0, vtable 0x5D9F4C)
 * @details
 *   the Mission CD's Conflict/Settlement screen (dialog 4, procedure 0x5468B0): factory, ctor, dtors, Run, HandleEvent (0x1B66 settlement missions with campaign 8, 0x1B67 conflict missions with campaign 9, 0x1B68 back and Esc), Open, InitButtons (0x546740), DialogProc. Checked in game: settlement 1 and 2 (cheats; the gating by progress), conflict 1, Esc; identical to the original. Back button 0x794 not clicked.
 */

/*
 * CStateMDCampaignsEcoConflict.cpp - CStateMDCampaignsEcoConflict, the Mission CD's Eco and Conflict campaigns screen
 * (dialog 4 of the Mission CD start screens). Factory 0x4DA2F0, ctor 0x4DA350, dtor 0x4DA3F0/0x4DA410, Run 0x4DA640,
 * HandleEvent 0x4DA460, Open 0x4DA6B0, InitButtons 0x546740, DialogProc 0x5468B0 (all original addresses).
 */
#include "msvc6.h"
#include "game/CGameStateHandler_Render.hpp"
#include "game/SendCommand.hpp"
#include "game/states/campaigns/CStateCampaign3X3.hpp"
#include "resources/GuiSound.hpp"
#include "addons/CMissionCD.hpp"
#include "engine/IGuiEngine.hpp"
#include "engine/IGfxEngine.hpp"
#include "game/states/MenuStateCommon.hpp"
#include "engine/IEventEngine.hpp"
#include "resources/CTextManager.hpp"
#include "game/states/CGameState.hpp"
#include "game/CGameStateHandler.hpp"
#include "game/states/campaigns/CStateMDCampaigns.hpp"
#include "game/states/campaigns/CStateMDBriefing.hpp"
#include "game/states/campaigns/CStateMDCampaignsEcoConflict.hpp"
#include "game/StateList.hpp"
#include "engine/GuiDialog.hpp"
#include "util/Log.hpp"

using engine::CEvn_Event;
using ::game::states::CGameState;
using ::game::CGameStateHandler;
using ::game::states::addons::CStateMDCampaignsEcoConflict;

#define MD_ECO_DLG               engine::GuiDialog::Dialog04       /* the Eco and Conflict screen in the Mission CD start screens */
#define MD_ECO_PROC              ((GuiDialogProc)&CStateMDCampaignsEcoConflict::DialogProc) /* 0x5468B0 */
#define MD_ECO_CAMPAIGN_A        8       /* the first campaign of the screen (progress 0x7B4514, buttons 0x795..0x797) */
#define MD_ECO_CAMPAIGN_B        9       /* the second campaign (progress 0x7B4518, buttons 0x798..0x79A) */
#define MD_ECO_MENU_ID           0x11    /* ::game::states::campaigns::SCampaignMenuState::MenuId() while this screen is open */
#define CMD_MD_ECO_MISSION_A     0x1B66  /* wParam = mission 0..2 of campaign 8: pushes the briefing */
#define CMD_MD_ECO_MISSION_B     0x1B67  /* wParam = mission 0..2 of campaign 9: pushes the briefing */
#define CMD_MD_ECO_BACK          0x1B68  /* back to the campaigns menu (Esc sends it too) */
#define MD_ECO_TEXT_TITLE        0xBA8   /* the text of the control 0x79B */
#define MD_ECO_CTRL_TITLE        0x79B
#define MD_ECO_CTRL_BACK         0x794   /* the back button: the click table's index 0 */
#define MD_ECO_CTRL_COUNT        7       /* the controls 0x794..0x79A that the click table covers */
#define MD_ECO_CTRL_A_FIRST      0x795   /* campaign 8 buttons 0x795..0x797 */
#define MD_ECO_CTRL_B_FIRST      0x798   /* campaign 9 buttons 0x798..0x79A */

/* the texts of the six mission buttons 0x795..0x79A (campaign 8: 0x795..0x797, campaign 9: 0x798..0x79A) */
static const int kEcoButtonText[6] = {0xB85, 0xB87, 0xB89, 0xB6B, 0xB6D, 0xB6F};

/* 0x4DA2F0 */
CGameState *CC_CDECL CStateMDCampaignsEcoConflict::Create(int unused) { return new CStateMDCampaignsEcoConflict(unused); }

/* 0x4DA350: the Mission CD's dialog 4 is shown (through the add-on object), the two campaign progress values are read,
 * the dialog is opened */
CStateMDCampaignsEcoConflict::CStateMDCampaignsEcoConflict(int)
{
    engine::IGfxEngine *gfx = engine::IGfxEngine::Current();
    if (gfx == nullptr || !gfx->IsGuiMode())
        S4R_SetGuiGfxMode(engine::ScreenMode::kUnchanged);
    ::addons::CMissionCD::Current()->ShowStartScreen(MD_ECO_DLG, (int)(uintptr_t)MD_ECO_PROC);
    ::game::states::campaigns::SCampaignMenuState::MenuId() = MD_ECO_MENU_ID;
    CStateMDCampaignsEcoConflict::ProgressA() = S4R_GetCampaignProgress(MD_ECO_CAMPAIGN_A);
    CStateMDCampaignsEcoConflict::ProgressB() = S4R_GetCampaignProgress(MD_ECO_CAMPAIGN_B);
    S4R_Log("mission cd eco conflict campaign state created, progress %d %d", CStateMDCampaignsEcoConflict::ProgressA(), CStateMDCampaignsEcoConflict::ProgressB());
    Open();
}

/* 0x4DA410: the dialog is closed; the vtable is reset to the base class's afterwards, as the compiler writes it */
CStateMDCampaignsEcoConflict::~CStateMDCampaignsEcoConflict() { engine::IGuiEngine::Current()->CloseDialog(MD_ECO_DLG); }

/* 0x4DA6B0 */
void CStateMDCampaignsEcoConflict::Open() { engine::IGuiEngine::Current()->OpenDialog(MD_ECO_DLG, MD_ECO_PROC); }

/* 0x4DA640: a frame at most every 30 ms (the first call starts the clock) */
bool CStateMDCampaignsEcoConflict::Run()
{
    if (!(CStateMDCampaignsEcoConflict::RenderInit() & 1)) {
        CStateMDCampaignsEcoConflict::RenderInit() |= 1;
        CStateMDCampaignsEcoConflict::LastRender() = timeGetTime();
    }
    DWORD now = timeGetTime();
    if (CStateMDCampaignsEcoConflict::LastRender() + 30 < now) {
        CStateMDCampaignsEcoConflict::LastRender() = timeGetTime();
        engine::IGuiEngine::Current()->RenderGui();
        engine::IGfxEngine::Current()->RenderFrame(false, false);
        engine::IGfxEngine::Current()->ShowFrame();
    }
    return true;
}

/* 0x4DA460: Esc (key 0xB, VK_ESC) sends 0x1B68; 0x1B66 and 0x1B67 push the briefing of mission wParam (param = wParam << 16
 * | 8 for campaign 8, | 9 for campaign 9); 0x1B68 pushes the campaigns menu (param 1). Pushes are appended to the list. */
bool CStateMDCampaignsEcoConflict::HandleEvent(const CEvn_Event *ev)
{
    switch (ev->type) {
    case EV_KEY_B: /* Esc */
        if ((ev->wParam & 0xFFFF) != VK_ESC)
            return false;
        S4R_SendCommand(CMD_MD_ECO_BACK);
        return true;
    case CMD_MD_ECO_MISSION_A:
        CGameStateHandler::PushStateInlined(&::game::states::addons::CStateMDBriefing::Create, (int)((ev->wParam << 16) | MD_ECO_CAMPAIGN_A));
        break;
    case CMD_MD_ECO_MISSION_B:
        CGameStateHandler::PushStateInlined(&::game::states::addons::CStateMDBriefing::Create, (int)((ev->wParam << 16) | MD_ECO_CAMPAIGN_B));
        break;
    case CMD_MD_ECO_BACK:
        CGameStateHandler::PushStateInlined(&::game::states::addons::CStateMDCampaigns::Create, 1);
        break;
    default:
        return false;
    }
    ::game::CGameStateHandler::StateListChanged() = 1;
    return true;
}

/* 0x546740: the title and the six mission texts, and the mission buttons enabled by the progress: 0x795 and 0x798 are
 * always enabled; 0x796 and 0x797 need progress 1 and 2 of campaign 8, 0x799 and 0x79A progress 1 and 2 of campaign 9.
 * Nothing is done without a text manager. */
void CStateMDCampaignsEcoConflict::InitButtons()
{
    resources::CTextManager *texts = resources::CTextManager::Current();
    if (texts == nullptr)
        return;
    engine::IGuiEngine::Current()->SetText(MD_ECO_DLG, MD_ECO_CTRL_TITLE, texts->GetText(MD_ECO_TEXT_TITLE));
    for (int i = 0; i < 6; i++) {
        int ctrl = (i < 3) ? MD_ECO_CTRL_A_FIRST + i : MD_ECO_CTRL_B_FIRST + (i - 3);
        engine::IGuiEngine::Current()->SetText(MD_ECO_DLG, ctrl, texts->GetText(kEcoButtonText[i]));
    }
    engine::IGuiEngine::Current()->EnableControl(MD_ECO_DLG, 0x796, CStateMDCampaignsEcoConflict::ProgressA() >= 1);
    engine::IGuiEngine::Current()->EnableControl(MD_ECO_DLG, 0x797, CStateMDCampaignsEcoConflict::ProgressA() >= 2);
    engine::IGuiEngine::Current()->EnableControl(MD_ECO_DLG, 0x799, CStateMDCampaignsEcoConflict::ProgressB() >= 1);
    engine::IGuiEngine::Current()->EnableControl(MD_ECO_DLG, 0x79A, CStateMDCampaignsEcoConflict::ProgressB() >= 2);
}

/* 0x5468B0: dialog 4 of the Mission CD start screens. Open: InitButtons. Hover (1): the sound by bit 16 of param.
 * Click (3): sound 2, then back 0x1B68 (control 0x794), the campaign 8 missions 0x1B66 (0x795..0x797) or the campaign 9
 * missions 0x1B67 (0x798..0x79A), wParam = the mission. Tooltips (8, 9): the text of param (param -1 = the empty
 * text) through SetTooltip / SetTooltipExt. Other events: handled (true). */
bool CC_CDECL CStateMDCampaignsEcoConflict::DialogProc(int event, int ctrl, int param)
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
        unsigned index = (unsigned)(ctrl & 0xFFFF) - MD_ECO_CTRL_BACK;
        if (index >= MD_ECO_CTRL_COUNT)
            break;
        S4R_GuiSound(2);
        if (index == 0)
            S4R_SendCommand(CMD_MD_ECO_BACK, 0, 0);
        else if (index <= 3)
            S4R_SendCommand(CMD_MD_ECO_MISSION_A, index - 1, 0);
        else
            S4R_SendCommand(CMD_MD_ECO_MISSION_B, index - 4, 0);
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
bool CC_THISCALL S4R_CStateMDCampaignsEcoConflict_Run(CStateMDCampaignsEcoConflict *self) { return self->CStateMDCampaignsEcoConflict::Run(); }
bool CC_THISCALL S4R_CStateMDCampaignsEcoConflict_HandleEvent(CStateMDCampaignsEcoConflict *self, const CEvn_Event *ev) { return self->CStateMDCampaignsEcoConflict::HandleEvent(ev); }
CStateMDCampaignsEcoConflict *CC_THISCALL S4R_CStateMDCampaignsEcoConflict_ctor(CStateMDCampaignsEcoConflict *self, int unused) { return new (self) CStateMDCampaignsEcoConflict(unused); }
CStateMDCampaignsEcoConflict *CC_THISCALL S4R_CStateMDCampaignsEcoConflict_DeletingDtor(CStateMDCampaignsEcoConflict *self, int flags)
{
    self->CStateMDCampaignsEcoConflict::~CStateMDCampaignsEcoConflict();
    if (flags & 1)
        operator delete(self);
    return self;
}
void CC_THISCALL S4R_CStateMDCampaignsEcoConflict_dtor(CStateMDCampaignsEcoConflict *self) { self->CStateMDCampaignsEcoConflict::~CStateMDCampaignsEcoConflict(); }
void CC_THISCALL S4R_CStateMDCampaignsEcoConflict_Open(CStateMDCampaignsEcoConflict *self) { self->CStateMDCampaignsEcoConflict::Open(); }
void CC_CDECL S4R_CStateMDCampaignsEcoConflict_InitButtons() { CStateMDCampaignsEcoConflict::InitButtons(); }
