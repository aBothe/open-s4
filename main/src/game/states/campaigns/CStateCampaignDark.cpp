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
#include "s4.h"
#include "engine/IGuiEngine.hpp"
#include "engine/IGfxEngine.hpp"
#include "game/states/MenuStateCommon.hpp"
#include "engine/IEventEngine.hpp"
#include "game/states/CGameState.hpp"
#include "game/states/CStateVideo.hpp"
#include "game/CGameStateHandler.hpp"
#include "game/states/campaigns/CStateCampaignDark.hpp"
#include "game/states/campaigns/AOCampaignCommon.hpp"

using engine::CEvn_Event;
using ::game::states::CGameState;
using ::game::CGameStateHandler;
using ::game::states::campaigns::CStateCampaignDark;

#define DLG_CAMPAIGN_DARK         9
#define CampaignDarkDialogProc    ((GuiDialogProc)0x00535270) /* original */
#define CMD_DARK_START            0x64 /* wParam = the chosen mission (0..11) */
#define CMD_DARK_LOCAL_TYPE       0x65 /* pushes the single player type menu; Esc sends it too */
#define STATE_VIDEO_FACTORY       (&::game::states::menus::CStateVideo::Create) /* 0x4DDE70 */
#define g_darkMenuId              g_aoCampaignMenu   /* set to 7 by this menu (see CStateCampaign3X3) */
#define g_darkProgress            GAME_VAR(int, 0x007B4504)   /* GetCampaignProgress(4) when the menu opens */
#define g_darkRenderInit          GAME_VAR(uint8_t, 0x007B4560)
#define g_darkLastRender          GAME_VAR(DWORD, 0x007B4564)

/* 0x4C2DF0 */
CGameState *CC_CDECL CStateCampaignDark::Create(int unused) { return new CStateCampaignDark(unused); }

/* 0x4C2E50 */
CStateCampaignDark::CStateCampaignDark(int)
{
    /* the game's vtable 0x005D8C1C replaces the compiled one: the game's dynamic_cast reads the RTTI locator at vptr[-1] (see CStateMDRandomMapParameters) */
    *(void **)this = (void *)0x005D8C1C;
    g_darkMenuId   = 7;
    g_darkProgress = S4R_GetCampaignProgress(4);
    Open();
}

/* 0x4C2ED0 */
CStateCampaignDark::~CStateCampaignDark() { engine::IGuiEngine::Current()->CloseDialog(DLG_CAMPAIGN_DARK); }

/* 0x4C31D0 */
void CStateCampaignDark::Open() { engine::IGuiEngine::Current()->OpenDialog(DLG_CAMPAIGN_DARK, CampaignDarkDialogProc); }

/* 0x4C3160: a frame at most every 30 ms (the first call starts the clock) */
bool CStateCampaignDark::Run()
{
    if (!(g_darkRenderInit & 1)) {
        g_darkRenderInit |= 1;
        g_darkLastRender = timeGetTime();
    }
    DWORD now = timeGetTime();
    if (g_darkLastRender + 30 < now) {
        g_darkLastRender = timeGetTime();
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
        if (g_cfgPlayIntro == 1) {
            if (mission == 0)
                CGameStateHandler::PushState(STATE_VIDEO_FACTORY, 2);
            else if (mission == 2)
                CGameStateHandler::PushState(STATE_VIDEO_FACTORY, 3);
            else if (mission == 4)
                CGameStateHandler::PushStateInlined(STATE_VIDEO_FACTORY, 4);
            else if (mission == 9)
                CGameStateHandler::PushStateInlined(STATE_VIDEO_FACTORY, 5);
        }
        CGameStateHandler::PushState(STATE_BRIEFING, (int)((mission << 16) | 4));
        g_stateListChanged = 1;
        return true;
    }
    case CMD_DARK_LOCAL_TYPE:
        CGameStateHandler::PushState(STATE_LOCAL_TYPE, 0);
        g_stateListChanged = 1;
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