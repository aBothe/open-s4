/**
 * @file AOCampaignCommon.cpp
 * @brief game::states::addons::aocampaign (helper, not a class, not hooked)
 * @details
 *   the shared code of the six Add-On campaign screens: the start (EnterScreen, the progress), the frame (RunFrame), HandleEvent, InitTexts and DialogProc, driven by a per-screen ScreenLayout table at the top of each campaign .cpp. Checked through the screens below.
 */

/*
 * AOCampaignCommon.cpp - the code of the six Add-On campaign screens that is the same in all of them (see
 * AOCampaignCommon.hpp). The originals (CStateAOCampaignBonus 0x4BE940.., Mayan 0x4BED10.., Roman 0x4BF0E0..,
 * Settle 0x4BFAA0.., Trojan 0x4BFE70.., Viking 0x4C0330..) and their dialog helpers have the same code, with the
 * differences as the constants of their ScreenLayout tables.
 */
#include "game/states/campaigns/CStateAOBriefing.hpp"
#include "msvc6.h"
#include "game/CGameStateHandler_Render.hpp"
#include "game/SendCommand.hpp"
#include "game/states/campaigns/CStateCampaign3X3.hpp"
#include "resources/GuiSound.hpp"
#include "addons/CAddOn.hpp"
#include "engine/IGuiEngine.hpp"
#include "engine/IGfxEngine.hpp"
#include "engine/IEventEngine.hpp"
#include "resources/CTextManager.hpp"
#include "game/states/CGameState.hpp"
#include "game/CGameStateHandler.hpp"
#include "game/states/campaigns/CStateAOCampaigns.hpp"
#include "game/states/campaigns/AOCampaignCommon.hpp"
#include "game/StateList.hpp"
#include "game/states/campaigns/ScreenLayout.hpp"
#include "game/GameState.hpp"
#include "config/CConfigManager.hpp"
#include "game/states/CStateVideo.hpp"
#include "engine/GuiDialog.hpp"

using engine::CEvn_Event;
using ::game::CGameStateHandler;

#define AO_EV_KEY_B        0x0B /* keyboard events: wParam = virtual key */
#define AO_VK_ESC          0x1B
#define AO_FRAME_MS        30   /* the screen is drawn at most every 30 ms */
#define AO_GUI_SOUND_CLICK 2    /* GuiSound 2: a click */
#define AO_GUI_SOUND_HOVER_ON 1 /* hover: the sound 1 when bit 16 of param is set, else 0 */
/* the briefing of a mission: CStateAOBriefing (factory 0x4BCAD0, 16-byte object), param = wParam << 16 | campaign */

namespace game::states::addons::aocampaign {

/* the start of a screen, as the six constructors do it: the GUI mode is set when needed, the add-on start screen is
 * shown through the add-on object (its vtable slot 0xC, as the original calls it), the menu id is set and the
 * progress of the campaign is read */
int EnterScreen(engine::GuiDialog dialog, GuiDialogProc proc, int menuId, int campaign)
{
    engine::IGfxEngine *gfx = engine::IGfxEngine::Current();
    if (gfx == nullptr || !gfx->IsGuiMode())
        S4R_SetGuiGfxMode(engine::ScreenMode::kUnchanged);
    ::addons::CAddOn::Current()->ShowStartScreen(dialog, (int)(uintptr_t)proc);
    /* the menu id of the screen (the Mission CD and Add-On campaign screens all set it) */
    ::game::states::campaigns::SCampaignMenuState::MenuId() = menuId;
    return S4R_GetCampaignProgress(campaign);
}

/* OpenDialog(dialog, proc) */
void OpenScreen(engine::GuiDialog dialog, GuiDialogProc proc)
{
    engine::IGuiEngine::Current()->OpenDialog(dialog, proc);
}

/* CloseDialog(dialog) */
void CloseScreen(engine::GuiDialog dialog)
{
    engine::IGuiEngine::Current()->CloseDialog(dialog);
}

/* a frame at most every 30 ms (the first call starts the clock) */
bool RunFrame(uint8_t &initFlag, DWORD &lastRender)
{
    if (!(initFlag & 1)) {
        initFlag |= 1;
        lastRender = timeGetTime();
    }
    DWORD now = timeGetTime();
    if (lastRender + AO_FRAME_MS < now) {
        lastRender = timeGetTime();
        engine::IGuiEngine::Current()->RenderGui();
        engine::IGfxEngine::Current()->RenderFrame(false, false);
        engine::IGfxEngine::Current()->ShowFrame();
    }
    return true;
}

/* the state is appended to the end of the state list (the original's inlined list insert) */
static void PushBackState(GameStateFactory factory, int param)
{
    GameState state = {factory, param};
    ::game::StateList::Instance().PushBack(&state);
}

/* the events: Esc is sent by the screen as escCommand (this function only returns true for it); the mission
 * command pushes the briefing of wParam (the intro video first for mission 0 of Trojan); the back command pushes the
 * Add-On campaigns menu (param 1). The pushes set the state list's changed flag. */
bool HandleEvent(const CEvn_Event *ev, const ScreenLayout &layout)
{
    if (ev->type == AO_EV_KEY_B) {
        if ((ev->wParam & 0xFFFF) != AO_VK_ESC)
            return false;
        S4R_SendCommand(layout.escCommand);
        return true;
    }
    if (ev->type == (unsigned)layout.missionCommand) {
        if (layout.introOnFirstMission && ev->wParam == 0 && ::config::CConfigManager::PlayIntro() == 1)
            PushBackState(&::game::states::menus::CStateVideo::Create, 8); /* the intro video (index 8) before the first mission */
        PushBackState(&game::states::addons::CStateAOBriefing::Create, (int)((ev->wParam << 16) | (unsigned)layout.campaign));
    } else if (ev->type == (unsigned)layout.backCommand) {
        PushBackState(&::game::states::addons::CStateAOCampaigns::Create, 1);
    } else {
        return false;
    }
    ::game::CGameStateHandler::StateListChanged() = 1;
    return true;
}

/* the title, the mission texts and the enabled mission buttons (nothing is done without a text manager) */
void InitTexts(const ScreenLayout &layout, int progress)
{
    resources::CTextManager *texts = resources::CTextManager::Current();
    if (texts == nullptr)
        return;
    engine::IGuiEngine *gui = engine::IGuiEngine::Current();
    gui->SetText(layout.dialog, layout.titleCtrl, texts->GetText(layout.titleText));
    for (int i = 0; i < layout.textCount; i++)
        gui->SetText(layout.dialog, layout.texts[i].ctrl, texts->GetText(layout.texts[i].text));
    for (int i = 0; i < layout.enableCount; i++)
        gui->EnableControl(layout.dialog, layout.enables[i].ctrl, progress >= layout.enables[i].progress);
}

/* the dialog procedure: open (InitTexts), hover (the sound by bit 16 of param), click (the table), tooltips (8, 9:
 * the text of param, -1 = the empty text). Other events are handled (true). */
bool DialogProc(int event, int ctrl, int param, const ScreenLayout &layout, int progress)
{
    if (engine::IEventEngine::Current() == nullptr)
        return false;
    switch (event) {
    case GUI_EVENT_OPEN:
        InitTexts(layout, progress);
        break;
    case GUI_EVENT_HOVER:
        S4R_GuiSound(param & 0x10000 ? AO_GUI_SOUND_HOVER_ON : 0);
        break;
    case GUI_EVENT_CLICK: {
        unsigned index = (unsigned)(ctrl & 0xFFFF) - (unsigned)layout.firstClickCtrl;
        if (index >= (unsigned)layout.clickCount)
            break;
        uint8_t action = layout.clickActions[index];
        if (action == AO_ACTION_NONE)
            break;
        S4R_GuiSound(AO_GUI_SOUND_CLICK);
        if (action == AO_ACTION_BACK)
            S4R_SendCommand(layout.backCommand, 0, 0);
        else
            S4R_SendCommand(layout.missionCommand, action, 0);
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

}
