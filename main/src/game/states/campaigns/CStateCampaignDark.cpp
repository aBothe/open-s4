/**
 * @file CStateCampaignDark.cpp
 * @brief CStateCampaignDark (0x4C2DF0-0x4C31D0, vtable 0x5D8C1C)
 * @details
 *   the Dark Tribe campaign menu (dialog 9, procedure 0x535270 original, 12 missions). Mission n (command 0x64) pushes the intro videos when ShowVideos is on (0x4DDE70, indices 2, 3, 4, 5 for missions 1, 3, 5, 10), then the briefing of the mission (0x4C0EB0, parameter mission << 16
 *   4). Esc sends 0x65, which pushes the single player type menu. Checked: all 12 missions open their briefing, load their map and are won with the cheats (two rebuilt runs, log and screenshots; the briefing titles match the original, e.g. mission 6 "Alles was glitzert"). After mission 12 the game returns to the main menu. One run crashed in mss32.dll (sound) while mission 6 loaded; the second run and the original (same clicks) did not crash. The videos of missions 5 and 10 are linked into the list by the helpers 0x4C0200/0x4C0230 in the original; the rebuild pushes them with PushStateInlined (not verified against the list order). Namespace game::states::campaigns.
 */

/*
 * CStateCampaignDark.cpp - CStateCampaignDark, the Dark Tribe campaign menu (dialog 9)
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "game/states/StateFactories.hpp"
#include "engine/IGuiEngine.hpp"
#include "engine/IGfxEngine.hpp"
#include "resources/CTextManager.hpp"
#include "game/states/MenuStateCommon.hpp"
#include "engine/IEventEngine.hpp"
#include "game/states/CGameState.hpp"
#include "game/states/CStateVideo.hpp"
#include "game/CGameStateHandler.hpp"
#include "game/states/campaigns/CStateCampaignDark.hpp"
#include "game/states/campaigns/AOCampaignCommon.hpp"
#include "config/CConfigManager.hpp"
#include "game/states/CStateBriefing.hpp"
#include "game/states/CStateLocalType.hpp"

using engine::CEvn_Event;
using ::game::states::CGameState;
using ::game::CGameStateHandler;
using ::game::states::campaigns::CStateCampaignDark;

#define DLG_CAMPAIGN_DARK         9
#define CMD_DARK_START            0x64 /* wParam = the chosen mission (0..11) */
#define CMD_DARK_LOCAL_TYPE       0x65 /* pushes the single player type menu; Esc sends it too */
#define STATE_VIDEO_FACTORY       (&::game::states::menus::CStateVideo::Create) /* 0x4DDE70 */

/* 0x4C2DF0 */
CGameState *CC_CDECL CStateCampaignDark::Create(int unused) { return new CStateCampaignDark(unused); }

/* 0x4C2E50 */
CStateCampaignDark::CStateCampaignDark(int)
{
    /* the game's vtable 0x005D8C1C replaces the compiled one: the game's dynamic_cast reads the RTTI locator at vptr[-1] (see CStateMDRandomMapParameters) */
    *(void **)this = (void *)EXE_ADDRESS(0x005D8C1C);
    /* the menu id of this screen is 7 (see CStateCampaign3X3) */
    ::game::states::campaigns::SCampaignMenuState::MenuId() = 7;
    CStateCampaignDark::Progress() = S4R_GetCampaignProgress(4);
    Open();
}

/* 0x4C2ED0 */
CStateCampaignDark::~CStateCampaignDark() { engine::IGuiEngine::Current()->CloseDialog(DLG_CAMPAIGN_DARK); }

/* 0x4C31D0 */
void CStateCampaignDark::Open() { engine::IGuiEngine::Current()->OpenDialog(DLG_CAMPAIGN_DARK, S4R_CStateCampaignDark_DialogProc); }

/* 0x4C3160: a frame at most every 30 ms (the first call starts the clock) */
bool CStateCampaignDark::Run()
{
    if (!(CStateCampaignDark::RenderInit() & 1)) {
        CStateCampaignDark::RenderInit() |= 1;
        CStateCampaignDark::LastRender() = timeGetTime();
    }
    DWORD now = timeGetTime();
    if (CStateCampaignDark::LastRender() + 30 < now) {
        CStateCampaignDark::LastRender() = timeGetTime();
        engine::IGuiEngine::Current()->RenderGui();
        engine::IGfxEngine::Current()->RenderFrame(false, false);
        engine::IGfxEngine::Current()->ShowFrame();
    }
    return true;
}

/* 0x4C2F20: Esc (key 0xB) sends command 0x65; a campaign choice (0x64) pushes the intro videos when ShowVideos
 * is on, then the briefing of the mission (parameter: the mission << 16 | 4); 0x65 pushes the single player type */
bool CStateCampaignDark::HandleEvent(const CEvn_Event *ev)
{
    switch (ev->type) {
    case EV_KEY_B:
        if ((ev->wParam & 0xFFFF) != VK_ESC)
            return false;
        S4R_SendCommand(CMD_DARK_LOCAL_TYPE);
        return true;
    case CMD_DARK_START: {
        unsigned mission = ev->wParam;
        if (::config::CConfigManager::PlayIntro() == 1) {
            if (mission == 0)
                CGameStateHandler::PushState(STATE_VIDEO_FACTORY, 2);
            else if (mission == 2)
                CGameStateHandler::PushState(STATE_VIDEO_FACTORY, 3);
            else if (mission == 4)
                CGameStateHandler::PushStateInlined(STATE_VIDEO_FACTORY, 4);
            else if (mission == 9)
                CGameStateHandler::PushStateInlined(STATE_VIDEO_FACTORY, 5);
        }
        CGameStateHandler::PushState(&::game::states::campaigns::CStateBriefing::Create, (int)((mission << 16) | 4));
        ::game::CGameStateHandler::StateListChanged() = 1;
        return true;
    }
    case CMD_DARK_LOCAL_TYPE:
        CGameStateHandler::PushState(&::game::states::campaigns::CStateLocalType::Create, 0);
        ::game::CGameStateHandler::StateListChanged() = 1;
        return true;
    default:
        return false;
    }
}

/* hook entry points: qualified calls with `this` in ECX, see CGameState.hpp */
CStateCampaignDark *CC_THISCALL S4R_CStateCampaignDark_ctor(CStateCampaignDark *self, int unused) { return new (self) CStateCampaignDark(unused); }
void CC_THISCALL S4R_CStateCampaignDark_dtor(CStateCampaignDark *self) { self->CStateCampaignDark::~CStateCampaignDark(); }
CStateCampaignDark *CC_THISCALL S4R_CStateCampaignDark_DeletingDtor(CStateCampaignDark *self, int flags)
{
    self->CStateCampaignDark::~CStateCampaignDark();
    if (flags & 1)
        operator delete(self);
    return self;
}
bool CC_THISCALL S4R_CStateCampaignDark_Run(CStateCampaignDark *self) { return self->CStateCampaignDark::Run(); }
bool CC_THISCALL S4R_CStateCampaignDark_HandleEvent(CStateCampaignDark *self, const CEvn_Event *ev) { return self->CStateCampaignDark::HandleEvent(ev); }
void CC_THISCALL S4R_CStateCampaignDark_Open(CStateCampaignDark *self) { self->CStateCampaignDark::Open(); }

/* 0x534FB0 (cdecl, no arguments; ret 0): the texts of dialog 9, then the disabled controls by the progress (see the header). The
 * progress is read with an unsigned compare (ja in the original): a negative value disables nothing. Order of the calls as the original. */
void CC_CDECL CStateCampaignDark::RefreshTexts()
{
    ::resources::CTextManager *const texts = ::resources::CTextManager::Current();
    if (texts == nullptr)
        return;
    ::engine::IGuiEngine *const gui = ::engine::IGuiEngine::Current();
    gui->SetText(DLG_CAMPAIGN_DARK, 0x81F, texts->GetText(0x8D8));
    gui->SetText(DLG_CAMPAIGN_DARK, 0x821, texts->GetText(0x318));
    gui->SetText(DLG_CAMPAIGN_DARK, 0x822, texts->GetText(0x319));
    gui->SetText(DLG_CAMPAIGN_DARK, 0x823, texts->GetText(0x31C));
    gui->SetText(DLG_CAMPAIGN_DARK, 0x824, texts->GetText(0x31D));
    gui->SetText(DLG_CAMPAIGN_DARK, 0x825, texts->GetText(0x31E));
    gui->SetText(DLG_CAMPAIGN_DARK, 0x826, texts->GetText(0x31F));
    gui->SetText(DLG_CAMPAIGN_DARK, 0x827, texts->GetText(0xE9B));
    gui->SetText(DLG_CAMPAIGN_DARK, 0x828, texts->GetText(0xE9C));
    gui->SetText(DLG_CAMPAIGN_DARK, 0x829, texts->GetText(0xE9D));
    gui->SetText(DLG_CAMPAIGN_DARK, 0x82A, texts->GetText(0xE9E));
    gui->SetText(DLG_CAMPAIGN_DARK, 0x82B, texts->GetText(0xE9F));
    gui->SetText(DLG_CAMPAIGN_DARK, 0x82C, texts->GetText(0xEA0));
    /* the original's jump table (0x535240): progress k disables 0x822 + k up to 0x82C, falling through the cases */
    const unsigned progress = static_cast<unsigned>(CStateCampaignDark::Progress());
    if (progress > 10)
        return;
    for (int ctrl = 0x822 + static_cast<int>(progress); ctrl <= 0x82C; ++ctrl)
        gui->EnableControl(DLG_CAMPAIGN_DARK, ctrl, false);
}

void CC_CDECL S4R_CStateCampaignDark_RefreshTexts(void) { CStateCampaignDark::RefreshTexts(); }

/* 0x535270 (GuiDialogProc of dialog 9, the Dark Tribe campaign menu; cdecl, three arguments: event, ctrl, param; ret; returns al).
 * Without the event engine it returns false. Events: 0 the texts (RefreshTexts, 0x534FB0); 1 GuiSound 1 when bit 16 of param
 * is set, else 0; 3 the buttons (ctrl & 0xFFFF): 0x820 sends 0x65 (the single player type menu), 0x821 to 0x82C send 0x64 with
 * the mission (ctrl - 0x821, 0 to 11) as wParam; each plays GuiSound 2 first; 8 and 9 set the tooltip (or the extended one) to
 * the text of param, -1 is blank. Every other event returns true with nothing done. */
bool CC_CDECL S4R_CStateCampaignDark_DialogProc(int event, int ctrl, int param)
{
    if (engine::IEventEngine::Current() == NULL)
        return false;
    switch (event) {
    case 0:
        CStateCampaignDark::RefreshTexts();
        break;
    case 1:
        S4R_GuiSound((((unsigned)param >> 16) & 1) != 0 ? 1 : 0);
        break;
    case 3: {
        const unsigned button = (unsigned)ctrl & 0xFFFF;
        if (button == 0x820) {
            S4R_GuiSound(2);
            S4R_SendCommand(CMD_DARK_LOCAL_TYPE);
        } else if (button >= 0x821 && button <= 0x82C) {
            S4R_GuiSound(2);
            S4R_SendCommand(CMD_DARK_START, button - 0x821);
        }
        break;
    }
    case 8:
        SetTooltip(param);
        break;
    case 9:
        SetTooltipExt(param);
        break;
    default:
        break;
    }
    return true;
}