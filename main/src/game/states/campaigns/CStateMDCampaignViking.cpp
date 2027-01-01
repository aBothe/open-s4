/**
 * @file CStateMDCampaignViking.cpp
 * @brief CStateMDCampaignViking (0x4DA750-0x4DAA80, 0x546D70-0x546EB0, vtable 0x5DA030)
 * @details
 *   the Mission CD's Viking campaign screen (dialog 3, procedure 0x546EB0): factory, ctor, dtors, Run, HandleEvent (0x1B64 missions with campaign 6, 0x1B65 back and Esc), Open, InitButtons (0x546D70), DialogProc. Checked in game: missions 1 and 2 (cheats), Esc; identical to the original. Back button 0x79D not clicked.
 */

/*
 * CStateMDCampaignViking.cpp - CStateMDCampaignViking, the Mission CD's Viking campaign screen (dialog 3 of the Mission CD
 * start screens). Factory 0x4DA750, ctor 0x4DA7B0, dtor 0x4DA840/0x4DA860, Run 0x4DAA10, HandleEvent 0x4DA8B0,
 * Open 0x4DAA80, InitButtons 0x546D70, DialogProc 0x546EB0 (all original addresses).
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
#include "game/states/campaigns/CStateMDCampaignViking.hpp"
#include "game/StateList.hpp"
#include "engine/GuiDialog.hpp"
#include "util/Log.hpp"

using engine::CEvn_Event;
using ::game::states::CGameState;
using ::game::CGameStateHandler;
using ::game::states::addons::CStateMDCampaignViking;

#define MD_VIKING_DLG            engine::GuiDialog::Dialog03       /* the Viking campaign screen in the Mission CD start screens */
#define MD_VIKING_PROC           ((GuiDialogProc)&CStateMDCampaignViking::DialogProc) /* 0x546EB0 */
#define MD_VIKING_CAMPAIGN       6       /* the campaign number of the Vikings (the progress and the briefing's param) */
#define MD_VIKING_MENU_ID        0x10    /* ::game::states::campaigns::SCampaignMenuState::MenuId() while this screen is open */
#define MD_VIKING_PROGRESS_SLOTS 4       /* missions 2..5 are enabled by progress 1..4 */
#define CMD_MD_VIKING_MISSION    0x1B64  /* wParam = mission 0..4: pushes the briefing (CStateMDBriefing) */
#define CMD_MD_VIKING_BACK       0x1B65  /* back to the campaigns menu (Esc sends it too) */
#define MD_VIKING_TEXT_TITLE     0xBA4   /* the text of the control 0x79C */
#define MD_VIKING_CTRL_TITLE     0x79C
#define MD_VIKING_CTRL_BACK      0x79D   /* the back button: the click table's index 0 */
#define MD_VIKING_CTRL_FIRST     0x79E   /* mission buttons 0x79E..0x7A2 (mission 0..4) */
#define MD_VIKING_CTRL_COUNT     6       /* the controls 0x79D..0x7A2 that the click table covers */

/* the texts of the mission buttons 0x79E..0x7A2 */
static const int kVikingButtonText[MD_VIKING_PROGRESS_SLOTS + 1] = {0xB71, 0xB73, 0xB75, 0xB77, 0xB79};

/* 0x4DA750 */
CGameState *CC_CDECL CStateMDCampaignViking::Create(int unused) { return new CStateMDCampaignViking(unused); }

/* 0x4DA7B0: the Mission CD's dialog 3 is shown (through the add-on object), the campaign progress is read, the
 * dialog is opened */
CStateMDCampaignViking::CStateMDCampaignViking(int)
{
    engine::IGfxEngine *gfx = engine::IGfxEngine::Current();
    if (gfx == nullptr || !gfx->IsGuiMode())
        S4R_SetGuiGfxMode(engine::ScreenMode::kUnchanged);
    ::addons::CMissionCD::Current()->ShowStartScreen(MD_VIKING_DLG, (int)(uintptr_t)MD_VIKING_PROC);
    ::game::states::campaigns::SCampaignMenuState::MenuId() = MD_VIKING_MENU_ID;
    CStateMDCampaignViking::Progress() = S4R_GetCampaignProgress(MD_VIKING_CAMPAIGN);
    S4R_Log("mission cd viking campaign state created, progress %d", CStateMDCampaignViking::Progress());
    Open();
}

/* 0x4DA860: the dialog is closed; the vtable is reset to the base class's afterwards, as the compiler writes it */
CStateMDCampaignViking::~CStateMDCampaignViking() { engine::IGuiEngine::Current()->CloseDialog(MD_VIKING_DLG); }

/* 0x4DAA80 */
void CStateMDCampaignViking::Open() { engine::IGuiEngine::Current()->OpenDialog(MD_VIKING_DLG, MD_VIKING_PROC); }

/* 0x4DAA10: a frame at most every 30 ms (the first call starts the clock) */
bool CStateMDCampaignViking::Run()
{
    if (!(CStateMDCampaignViking::RenderInit() & 1)) {
        CStateMDCampaignViking::RenderInit() |= 1;
        CStateMDCampaignViking::LastRender() = timeGetTime();
    }
    DWORD now = timeGetTime();
    if (CStateMDCampaignViking::LastRender() + 30 < now) {
        CStateMDCampaignViking::LastRender() = timeGetTime();
        engine::IGuiEngine::Current()->RenderGui();
        engine::IGfxEngine::Current()->RenderFrame(false, false);
        engine::IGfxEngine::Current()->ShowFrame();
    }
    return true;
}

/* 0x4DA8B0: Esc (key 0xB, VK_ESC) sends 0x1B65; 0x1B64 pushes the briefing of mission wParam (param = wParam << 16 | 6,
 * campaign 6 = the Vikings) and 0x1B65 pushes the campaigns menu (param 1). Pushes are appended to the list. */
bool CStateMDCampaignViking::HandleEvent(const CEvn_Event *ev)
{
    switch (ev->type) {
    case EV_KEY_B: /* Esc */
        if ((ev->wParam & 0xFFFF) != VK_ESC)
            return false;
        S4R_SendCommand(CMD_MD_VIKING_BACK);
        return true;
    case CMD_MD_VIKING_MISSION:
        CGameStateHandler::PushStateInlined(&::game::states::addons::CStateMDBriefing::Create, (int)((ev->wParam << 16) | MD_VIKING_CAMPAIGN));
        break;
    case CMD_MD_VIKING_BACK:
        CGameStateHandler::PushStateInlined(&::game::states::addons::CStateMDCampaigns::Create, 1);
        break;
    default:
        return false;
    }
    ::game::CGameStateHandler::StateListChanged() = 1;
    return true;
}

/* 0x546D70: the title and the five mission texts, and the mission buttons enabled by the progress (button 0x79E is
 * always enabled; 0x79F..0x7A2 need progress 1..4). Nothing is done without a text manager. */
void CStateMDCampaignViking::InitButtons()
{
    resources::CTextManager *texts = resources::CTextManager::Current();
    if (texts == nullptr)
        return;
    engine::IGuiEngine::Current()->SetText(MD_VIKING_DLG, MD_VIKING_CTRL_TITLE, texts->GetText(MD_VIKING_TEXT_TITLE));
    for (int i = 0; i <= MD_VIKING_PROGRESS_SLOTS; i++)
        engine::IGuiEngine::Current()->SetText(MD_VIKING_DLG, MD_VIKING_CTRL_FIRST + i, texts->GetText(kVikingButtonText[i]));
    for (int i = 1; i <= MD_VIKING_PROGRESS_SLOTS; i++)
        engine::IGuiEngine::Current()->EnableControl(MD_VIKING_DLG, MD_VIKING_CTRL_FIRST + i, CStateMDCampaignViking::Progress() >= i);
}

/* 0x546EB0: dialog 3 of the Mission CD start screens. Open: InitButtons. Hover (1): the sound by bit 16 of param.
 * Click (3): sound 2, then back 0x1B65 (control 0x79D) or the mission command 0x1B64 (wParam = mission). Tooltips (8, 9):
 * the text of param (param -1 = the empty text) through SetTooltip / SetTooltipExt. Other events: handled (true). */
bool CC_CDECL CStateMDCampaignViking::DialogProc(int event, int ctrl, int param)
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
        unsigned index = (unsigned)(ctrl & 0xFFFF) - MD_VIKING_CTRL_BACK;
        if (index >= MD_VIKING_CTRL_COUNT)
            break;
        S4R_GuiSound(2);
        if (index == 0)
            S4R_SendCommand(CMD_MD_VIKING_BACK, 0, 0);
        else
            S4R_SendCommand(CMD_MD_VIKING_MISSION, index - 1, 0);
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
bool CC_THISCALL S4R_CStateMDCampaignViking_Run(CStateMDCampaignViking *self) { return self->CStateMDCampaignViking::Run(); }
bool CC_THISCALL S4R_CStateMDCampaignViking_HandleEvent(CStateMDCampaignViking *self, const CEvn_Event *ev) { return self->CStateMDCampaignViking::HandleEvent(ev); }
CStateMDCampaignViking *CC_THISCALL S4R_CStateMDCampaignViking_ctor(CStateMDCampaignViking *self, int unused) { return new (self) CStateMDCampaignViking(unused); }
CStateMDCampaignViking *CC_THISCALL S4R_CStateMDCampaignViking_DeletingDtor(CStateMDCampaignViking *self, int flags)
{
    self->CStateMDCampaignViking::~CStateMDCampaignViking();
    if (flags & 1)
        operator delete(self);
    return self;
}
void CC_THISCALL S4R_CStateMDCampaignViking_dtor(CStateMDCampaignViking *self) { self->CStateMDCampaignViking::~CStateMDCampaignViking(); }
void CC_THISCALL S4R_CStateMDCampaignViking_Open(CStateMDCampaignViking *self) { self->CStateMDCampaignViking::Open(); }
void CC_CDECL S4R_CStateMDCampaignViking_InitButtons() { CStateMDCampaignViking::InitButtons(); }
