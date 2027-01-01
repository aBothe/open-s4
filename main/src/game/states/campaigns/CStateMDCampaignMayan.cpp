/**
 * @file CStateMDCampaignMayan.cpp
 * @brief CStateMDCampaignMayan (0x4D9610-0x4D9940, 0x5456B0-0x5457F0, vtable 0x5D9CA0)
 * @details
 *   the Mission CD's Mayan campaign screen (dialog 2, procedure 0x5457F0): factory, ctor, dtors, Run, HandleEvent (0x1B62 missions with campaign 7, 0x1B63 back), Open, InitButtons (0x5456B0), DialogProc. Checked in game: missions 1 and 2 (cheats), Esc; identical to the original. Back button 0x76D not clicked.
 */

/*
 * CStateMDCampaignMayan.cpp - CStateMDCampaignMayan, the Mission CD's Mayan campaign screen (dialog 2 of the Mission CD
 * start screens). Factory 0x4D9610, ctor 0x4D9670, dtor 0x4D9700/0x4D9720, Run 0x4D98D0, HandleEvent 0x4D9770,
 * Open 0x4D9940, InitButtons 0x5456B0, DialogProc 0x5457F0 (all original addresses).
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
#include "game/states/campaigns/CStateMDCampaignMayan.hpp"
#include "game/StateList.hpp"
#include "engine/GuiDialog.hpp"
#include "util/Log.hpp"

using engine::CEvn_Event;
using ::game::states::CGameState;
using ::game::CGameStateHandler;
using ::game::states::addons::CStateMDCampaignMayan;

#define MD_MAYAN_DLG            engine::GuiDialog::Dialog02       /* the Mayan campaign screen in the Mission CD start screens */
#define MD_MAYAN_PROC           ((GuiDialogProc)&CStateMDCampaignMayan::DialogProc) /* 0x5457F0 */
#define MD_MAYAN_CAMPAIGN       7       /* the campaign number of the Mayans (the progress and the briefing's param) */
#define MD_MAYAN_MENU_ID        0x0F    /* ::game::states::campaigns::SCampaignMenuState::MenuId() while this screen is open */
#define CMD_MD_MAYAN_MISSION    0x1B62  /* wParam = mission 0..4: pushes the briefing (CStateMDBriefing) */
#define CMD_MD_MAYAN_BACK       0x1B63  /* back to the campaigns menu (Esc sends it too) */
#define MD_MAYAN_TEXT_TITLE     0xBAA   /* the text of the control 0x760 */
#define MD_MAYAN_CTRL_TITLE     0x760
#define MD_MAYAN_CTRL_FIRST     0x761   /* mission buttons 0x761..0x765 (mission 0..4) */
#define MD_MAYAN_CTRL_COUNT     0x0D    /* the controls 0x761..0x76D that the click table covers (13) */
#define MD_MAYAN_PROGRESS_SLOTS 4       /* missions 2..5 are enabled by progress 1..4 */

/* the click table of dialog 2: control 0x761 + index -> action (the original's jump table at 0x545BA0, bytes at 0x545BBC) */
enum { MAYAN_ACT_NONE = 6, MAYAN_ACT_BACK = 5 };
static const uint8_t kMayanClickAction[MD_MAYAN_CTRL_COUNT] = {
    0, 1, 2, 3, 4,                                        /* 0x761..0x765: missions 0..4 */
    MAYAN_ACT_NONE, MAYAN_ACT_NONE, MAYAN_ACT_NONE, MAYAN_ACT_NONE, MAYAN_ACT_NONE, MAYAN_ACT_NONE, MAYAN_ACT_NONE, /* 0x766..0x76C */
    MAYAN_ACT_BACK,                                       /* 0x76D: back */
};
/* the texts of the mission buttons 0x761..0x765 */
static const int kMayanButtonText[MD_MAYAN_PROGRESS_SLOTS + 1] = {0xB8B, 0xB8D, 0xB8F, 0xB91, 0xB93};

/* 0x4D9610 */
CGameState *CC_CDECL CStateMDCampaignMayan::Create(int unused) { return new CStateMDCampaignMayan(unused); }

/* 0x4D9670: the Mission CD's dialog 2 is shown (through the add-on object), the campaign progress is read, the
 * dialog is opened */
CStateMDCampaignMayan::CStateMDCampaignMayan(int)
{
    engine::IGfxEngine *gfx = engine::IGfxEngine::Current();
    if (gfx == nullptr || !gfx->IsGuiMode())
        S4R_SetGuiGfxMode(engine::ScreenMode::kUnchanged);
    ::addons::CMissionCD::Current()->ShowStartScreen(MD_MAYAN_DLG, (int)(uintptr_t)MD_MAYAN_PROC);
    ::game::states::campaigns::SCampaignMenuState::MenuId() = MD_MAYAN_MENU_ID;
    CStateMDCampaignMayan::Progress() = S4R_GetCampaignProgress(MD_MAYAN_CAMPAIGN);
    S4R_Log("mission cd mayan campaign state created, progress %d", CStateMDCampaignMayan::Progress());
    Open();
}

/* 0x4D9720: the dialog is closed; the vtable is reset to the base class's afterwards, as the compiler writes it */
CStateMDCampaignMayan::~CStateMDCampaignMayan() { engine::IGuiEngine::Current()->CloseDialog(MD_MAYAN_DLG); }

/* 0x4D9940 */
void CStateMDCampaignMayan::Open() { engine::IGuiEngine::Current()->OpenDialog(MD_MAYAN_DLG, MD_MAYAN_PROC); }

/* 0x4D98D0: a frame at most every 30 ms (the first call starts the clock) */
bool CStateMDCampaignMayan::Run()
{
    if (!(CStateMDCampaignMayan::RenderInit() & 1)) {
        CStateMDCampaignMayan::RenderInit() |= 1;
        CStateMDCampaignMayan::LastRender() = timeGetTime();
    }
    DWORD now = timeGetTime();
    if (CStateMDCampaignMayan::LastRender() + 30 < now) {
        CStateMDCampaignMayan::LastRender() = timeGetTime();
        engine::IGuiEngine::Current()->RenderGui();
        engine::IGfxEngine::Current()->RenderFrame(false, false);
        engine::IGfxEngine::Current()->ShowFrame();
    }
    return true;
}

/* 0x4D9770: Esc (key 0xB, VK_ESC) sends 0x1B63; 0x1B62 pushes the briefing of mission wParam (param = wParam << 16 | 7,
 * campaign 7 = the Mayans) and 0x1B63 pushes the campaigns menu (param 1). Pushes are appended to the list. */
bool CStateMDCampaignMayan::HandleEvent(const CEvn_Event *ev)
{
    switch (ev->type) {
    case EV_KEY_B: /* Esc */
        if ((ev->wParam & 0xFFFF) != VK_ESC)
            return false;
        S4R_SendCommand(CMD_MD_MAYAN_BACK);
        return true;
    case CMD_MD_MAYAN_MISSION:
        CGameStateHandler::PushStateInlined(&::game::states::addons::CStateMDBriefing::Create, (int)((ev->wParam << 16) | MD_MAYAN_CAMPAIGN));
        break;
    case CMD_MD_MAYAN_BACK:
        CGameStateHandler::PushStateInlined(&::game::states::addons::CStateMDCampaigns::Create, 1);
        break;
    default:
        return false;
    }
    ::game::CGameStateHandler::StateListChanged() = 1;
    return true;
}

/* 0x5456B0: the title and the five mission texts, and the mission buttons enabled by the progress (button 0x761 is
 * always enabled; 0x762..0x765 need progress 1..4). Nothing is done without a text manager. */
void CStateMDCampaignMayan::InitButtons()
{
    resources::CTextManager *texts = resources::CTextManager::Current();
    if (texts == nullptr)
        return;
    engine::IGuiEngine::Current()->SetText(MD_MAYAN_DLG, MD_MAYAN_CTRL_TITLE, texts->GetText(MD_MAYAN_TEXT_TITLE));
    for (int i = 0; i <= MD_MAYAN_PROGRESS_SLOTS; i++)
        engine::IGuiEngine::Current()->SetText(MD_MAYAN_DLG, MD_MAYAN_CTRL_FIRST + i, texts->GetText(kMayanButtonText[i]));
    for (int i = 1; i <= MD_MAYAN_PROGRESS_SLOTS; i++)
        engine::IGuiEngine::Current()->EnableControl(MD_MAYAN_DLG, MD_MAYAN_CTRL_FIRST + i, CStateMDCampaignMayan::Progress() >= i);
}

/* 0x5457F0: dialog 2 of the Mission CD start screens. Open: InitButtons. Hover (1): the sound by bit 16 of param.
 * Click (3): sound 2, then the mission command 0x1B62 (wParam = mission) or back 0x1B63 (table above). Tooltips (8, 9):
 * the text of param (param -1 = the empty text) through SetTooltip / SetTooltipExt. Other events: handled (true). */
bool CC_CDECL CStateMDCampaignMayan::DialogProc(int event, int ctrl, int param)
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
        unsigned index = (unsigned)(ctrl & 0xFFFF) - MD_MAYAN_CTRL_FIRST;
        if (index >= MD_MAYAN_CTRL_COUNT)
            break;
        uint8_t action = kMayanClickAction[index];
        if (action == MAYAN_ACT_NONE)
            break;
        S4R_GuiSound(2);
        if (action == MAYAN_ACT_BACK)
            S4R_SendCommand(CMD_MD_MAYAN_BACK, 0, 0);
        else
            S4R_SendCommand(CMD_MD_MAYAN_MISSION, action, 0);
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
bool CC_THISCALL S4R_CStateMDCampaignMayan_Run(CStateMDCampaignMayan *self) { return self->CStateMDCampaignMayan::Run(); }
bool CC_THISCALL S4R_CStateMDCampaignMayan_HandleEvent(CStateMDCampaignMayan *self, const CEvn_Event *ev) { return self->CStateMDCampaignMayan::HandleEvent(ev); }
CStateMDCampaignMayan *CC_THISCALL S4R_CStateMDCampaignMayan_ctor(CStateMDCampaignMayan *self, int unused) { return new (self) CStateMDCampaignMayan(unused); }
CStateMDCampaignMayan *CC_THISCALL S4R_CStateMDCampaignMayan_DeletingDtor(CStateMDCampaignMayan *self, int flags)
{
    self->CStateMDCampaignMayan::~CStateMDCampaignMayan();
    if (flags & 1)
        operator delete(self);
    return self;
}
void CC_THISCALL S4R_CStateMDCampaignMayan_dtor(CStateMDCampaignMayan *self) { self->CStateMDCampaignMayan::~CStateMDCampaignMayan(); }
void CC_THISCALL S4R_CStateMDCampaignMayan_Open(CStateMDCampaignMayan *self) { self->CStateMDCampaignMayan::Open(); }
void CC_CDECL S4R_CStateMDCampaignMayan_InitButtons() { CStateMDCampaignMayan::InitButtons(); }
