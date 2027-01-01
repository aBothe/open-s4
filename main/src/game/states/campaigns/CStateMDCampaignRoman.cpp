/**
 * @file CStateMDCampaignRoman.cpp
 * @brief CStateMDCampaignRoman (0x4D99E0-0x4D9D10, 0x545C50-0x545DA0, vtable 0x5D9D84)
 * @details
 *   the Mission CD's Roman campaign screen (dialog 1 of the Mission CD start screens, procedure 0x545D90): factory, ctor, dtors, Run, HandleEvent (0x1B60 briefing of mission 0..4 with campaign 5, 0x1B61 back), Open, InitButtons (0x545C50), DialogProc. Checked in game: opens from the hub's Roman figure, missions 1 and 2 reached (cheats), Esc to the briefing's screen and to the hub; screens and briefings identical to the original. Back button 0x77B not clicked.
 */

/*
 * CStateMDCampaignRoman.cpp - CStateMDCampaignRoman, the Mission CD's Roman campaign screen (dialog 1 of the Mission CD
 * start screens). Factory 0x4D99E0, ctor 0x4D9A40, dtor 0x4D9AD0/0x4D9AF0, Run 0x4D9CA0, HandleEvent 0x4D9B40,
 * Open 0x4D9D10, InitButtons 0x545C50, DialogProc 0x545D90 (all original addresses).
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
#include "game/states/campaigns/CStateMDCampaignRoman.hpp"
#include "game/StateList.hpp"
#include "engine/GuiDialog.hpp"
#include "util/Log.hpp"

using engine::CEvn_Event;
using ::game::states::CGameState;
using ::game::CGameStateHandler;
using ::game::states::addons::CStateMDCampaignRoman;

#define MD_ROMAN_DLG            engine::GuiDialog::Dialog01       /* the Roman campaign screen in the Mission CD start screens */
#define MD_ROMAN_PROC           ((GuiDialogProc)&CStateMDCampaignRoman::DialogProc) /* 0x545D90 */
#define MD_ROMAN_CAMPAIGN       5       /* the campaign number of the Romans (the progress and the briefing's param) */
#define MD_ROMAN_MENU_ID        0x0E    /* ::game::states::campaigns::SCampaignMenuState::MenuId() while this screen is open */
#define MD_ROMAN_PROGRESS_SLOTS 4       /* missions 2..5 are enabled by progress 1..4 */
#define CMD_MD_ROMAN_MISSION    0x1B60  /* wParam = mission 0..4: pushes the briefing (CStateMDBriefing) */
#define CMD_MD_ROMAN_BACK       0x1B61  /* back to the campaigns menu (Esc sends it too) */
#define MD_ROMAN_TEXT_TITLE     0xBA6   /* the text of the control 0x76E */
#define MD_ROMAN_TEXT_1         0xB7B   /* the texts of the mission buttons 0x76F..0x773 */
#define MD_ROMAN_TEXT_2         0xB7D
#define MD_ROMAN_TEXT_3         0xB7F
#define MD_ROMAN_TEXT_4         0xB81
#define MD_ROMAN_TEXT_5         0xB83
#define MD_ROMAN_CTRL_TITLE     0x76E
#define MD_ROMAN_CTRL_FIRST     0x76F   /* mission buttons 0x76F..0x773 (mission 0..4) */
#define MD_ROMAN_CTRL_LAST      0x773
#define MD_ROMAN_CTRL_BACK      0x77B   /* back button */
#define MD_ROMAN_CTRL_COUNT     0x0D    /* the controls 0x76F..0x77B that the click table covers (13) */

/* the click table of dialog 1: control 0x76F + index -> action (the original's jump table at 0x546140, bytes at 0x54615C) */
enum { ROMAN_ACT_NONE = 6, ROMAN_ACT_BACK = 5 };
static const uint8_t kRomanClickAction[MD_ROMAN_CTRL_COUNT] = {
    0, 1, 2, 3, 4,                                        /* 0x76F..0x773: missions 0..4 */
    ROMAN_ACT_NONE, ROMAN_ACT_NONE, ROMAN_ACT_NONE, ROMAN_ACT_NONE, ROMAN_ACT_NONE, ROMAN_ACT_NONE, ROMAN_ACT_NONE, /* 0x774..0x77A */
    ROMAN_ACT_BACK,                                       /* 0x77B: back */
};

/* 0x4D99E0 */
CGameState *CC_CDECL CStateMDCampaignRoman::Create(int unused) { return new CStateMDCampaignRoman(unused); }

/* 0x4D9A40: the Mission CD's dialog 1 is shown (through the add-on object), the campaign progress is read, the
 * dialog is opened */
CStateMDCampaignRoman::CStateMDCampaignRoman(int)
{
    engine::IGfxEngine *gfx = engine::IGfxEngine::Current();
    if (gfx == nullptr || !gfx->IsGuiMode())
        S4R_SetGuiGfxMode(engine::ScreenMode::kUnchanged);
    ::addons::CMissionCD::Current()->ShowStartScreen(MD_ROMAN_DLG, (int)(uintptr_t)MD_ROMAN_PROC);
    ::game::states::campaigns::SCampaignMenuState::MenuId() = MD_ROMAN_MENU_ID;
    CStateMDCampaignRoman::Progress() = S4R_GetCampaignProgress(MD_ROMAN_CAMPAIGN);
    S4R_Log("mission cd roman campaign state created, progress %d", CStateMDCampaignRoman::Progress());
    Open();
}

/* 0x4D9AF0: the dialog is closed; the vtable is reset to the base class's afterwards, as the compiler writes it */
CStateMDCampaignRoman::~CStateMDCampaignRoman() { engine::IGuiEngine::Current()->CloseDialog(MD_ROMAN_DLG); }

/* 0x4D9D10 */
void CStateMDCampaignRoman::Open() { engine::IGuiEngine::Current()->OpenDialog(MD_ROMAN_DLG, MD_ROMAN_PROC); }

/* 0x4D9CA0: a frame at most every 30 ms (the first call starts the clock) */
bool CStateMDCampaignRoman::Run()
{
    if (!(CStateMDCampaignRoman::RenderInit() & 1)) {
        CStateMDCampaignRoman::RenderInit() |= 1;
        CStateMDCampaignRoman::LastRender() = timeGetTime();
    }
    DWORD now = timeGetTime();
    if (CStateMDCampaignRoman::LastRender() + 30 < now) {
        CStateMDCampaignRoman::LastRender() = timeGetTime();
        engine::IGuiEngine::Current()->RenderGui();
        engine::IGfxEngine::Current()->RenderFrame(false, false);
        engine::IGfxEngine::Current()->ShowFrame();
    }
    return true;
}

/* 0x4D9B40: Esc (key 0xB, VK_ESC) sends 0x1B61; 0x1B60 pushes the briefing of mission wParam (param = wParam << 16 | 5,
 * campaign 5 = the Romans) and 0x1B61 pushes the campaigns menu (param 1). Pushes are appended to the list. */
bool CStateMDCampaignRoman::HandleEvent(const CEvn_Event *ev)
{
    switch (ev->type) {
    case EV_KEY_B: /* Esc */
        if ((ev->wParam & 0xFFFF) != VK_ESC)
            return false;
        S4R_SendCommand(CMD_MD_ROMAN_BACK);
        return true;
    case CMD_MD_ROMAN_MISSION:
        CGameStateHandler::PushStateInlined(&::game::states::addons::CStateMDBriefing::Create, (int)((ev->wParam << 16) | MD_ROMAN_CAMPAIGN));
        break;
    case CMD_MD_ROMAN_BACK:
        CGameStateHandler::PushStateInlined(&::game::states::addons::CStateMDCampaigns::Create, 1);
        break;
    default:
        return false;
    }
    ::game::CGameStateHandler::StateListChanged() = 1;
    return true;
}

/* 0x545C50: the title and the five mission texts (the Mission CD's texts), and the mission buttons enabled by the
 * progress (button 0x76F is always enabled; 0x770..0x773 need progress 1..4). Nothing is done without a text manager. */
void CStateMDCampaignRoman::InitButtons()
{
    resources::CTextManager *texts = resources::CTextManager::Current();
    if (texts == nullptr)
        return;
    engine::IGuiEngine::Current()->SetText(MD_ROMAN_DLG, MD_ROMAN_CTRL_TITLE, texts->GetText(MD_ROMAN_TEXT_TITLE));
    engine::IGuiEngine::Current()->SetText(MD_ROMAN_DLG, MD_ROMAN_CTRL_FIRST, texts->GetText(MD_ROMAN_TEXT_1));
    engine::IGuiEngine::Current()->SetText(MD_ROMAN_DLG, 0x770, texts->GetText(MD_ROMAN_TEXT_2));
    engine::IGuiEngine::Current()->SetText(MD_ROMAN_DLG, 0x771, texts->GetText(MD_ROMAN_TEXT_3));
    engine::IGuiEngine::Current()->SetText(MD_ROMAN_DLG, 0x772, texts->GetText(MD_ROMAN_TEXT_4));
    engine::IGuiEngine::Current()->SetText(MD_ROMAN_DLG, MD_ROMAN_CTRL_LAST, texts->GetText(MD_ROMAN_TEXT_5));
    for (int i = 1; i < MD_ROMAN_PROGRESS_SLOTS + 1; i++)
        engine::IGuiEngine::Current()->EnableControl(MD_ROMAN_DLG, MD_ROMAN_CTRL_FIRST + i, CStateMDCampaignRoman::Progress() >= i);
}

/* 0x545D90: dialog 1 of the Mission CD start screens. Open: InitButtons. Hover (1): the sound by bit 16 of param.
 * Click (3): sound 2, then the mission command 0x1B60 (wParam = mission) or back 0x1B61 (table above). Tooltips (8, 9):
 * the text of param (param -1 = the empty text) through SetTooltip / SetTooltipExt. Other events: handled (true). */
bool CC_CDECL CStateMDCampaignRoman::DialogProc(int event, int ctrl, int param)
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
        unsigned index = (unsigned)(ctrl & 0xFFFF) - MD_ROMAN_CTRL_FIRST;
        if (index >= MD_ROMAN_CTRL_COUNT)
            break;
        uint8_t action = kRomanClickAction[index];
        if (action == ROMAN_ACT_NONE)
            break;
        S4R_GuiSound(2);
        if (action == ROMAN_ACT_BACK)
            S4R_SendCommand(CMD_MD_ROMAN_BACK, 0, 0);
        else
            S4R_SendCommand(CMD_MD_ROMAN_MISSION, action, 0);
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
bool CC_THISCALL S4R_CStateMDCampaignRoman_Run(CStateMDCampaignRoman *self) { return self->CStateMDCampaignRoman::Run(); }
bool CC_THISCALL S4R_CStateMDCampaignRoman_HandleEvent(CStateMDCampaignRoman *self, const CEvn_Event *ev) { return self->CStateMDCampaignRoman::HandleEvent(ev); }
CStateMDCampaignRoman *CC_THISCALL S4R_CStateMDCampaignRoman_ctor(CStateMDCampaignRoman *self, int unused) { return new (self) CStateMDCampaignRoman(unused); }
CStateMDCampaignRoman *CC_THISCALL S4R_CStateMDCampaignRoman_DeletingDtor(CStateMDCampaignRoman *self, int flags)
{
    self->CStateMDCampaignRoman::~CStateMDCampaignRoman();
    if (flags & 1)
        operator delete(self);
    return self;
}
void CC_THISCALL S4R_CStateMDCampaignRoman_dtor(CStateMDCampaignRoman *self) { self->CStateMDCampaignRoman::~CStateMDCampaignRoman(); }
void CC_THISCALL S4R_CStateMDCampaignRoman_Open(CStateMDCampaignRoman *self) { self->CStateMDCampaignRoman::Open(); }
void CC_CDECL S4R_CStateMDCampaignRoman_InitButtons() { CStateMDCampaignRoman::InitButtons(); }
