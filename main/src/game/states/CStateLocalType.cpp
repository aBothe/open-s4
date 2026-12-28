/**
 * @file CStateLocalType.cpp
 * @brief CGameStateHandler, CStateLocalType: the single player screens
 * @details
 *   CStateLocalType, the "Single Player" screen (dialog 7): campaign or free game, AI level. CStateCampaign3X3 ("The
 *   Three Races Campaign", dialog 8). CStateBriefing, the mission briefing (dialog 0xA): OK loads the map and starts
 *   the game. CStateEndStatistic, the statistics (dialog 0xD). Their dialog procedures, and the campaign progress in
 *   `MiscData2.cfg`.
 */

/*
 * CStateLocalType.cpp - CStateLocalType, the "Single Player" screen (dialog 7): campaign / free game, AI level
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "game/CGameSettings.hpp"
#include "engine/IGuiEngine.hpp"
#include "resources/CTextManager.hpp"
#include "game/states/MenuStateCommon.hpp"
#include "engine/IEventEngine.hpp"
#include "game/states/CGameState.hpp"
#include "game/CGameStateHandler.hpp"
#include "game/states/CStateLocalType.hpp"
#include "game/GameState.hpp"
#include "game/states/CStateMainMenu.hpp"
#include "game/states/campaigns/CStateCampaign3X3.hpp"
#include "game/states/campaigns/CStateCampaignDark.hpp"
#include "game/states/lobby/CStateLobbyMapSettings.hpp"

using engine::CEvn_Event;
using ::game::states::CGameState;
using ::game::CGameStateHandler;
using ::game::states::campaigns::CStateLocalType;

CGameState *CC_CDECL CStateLocalType::Create(int param) { return new CStateLocalType(param); }

CStateLocalType::CStateLocalType(int)
{
    /* the game's vtable 0x005D9808 replaces the compiled one: the game's dynamic_cast reads the RTTI locator at vptr[-1] (see CStateMDRandomMapParameters) */
    *(void **)this = (void *)EXE_ADDRESS(0x005D9808);
    SetGuiModeIfNeeded();
    ::game::CGameSettings::ChosenAILevel() = ::game::CGameSettings::ConfiguredAILevel();
    Open();
    S4R_Log("single player state created");
}

CStateLocalType::~CStateLocalType() { engine::IGuiEngine::Current()->CloseDialog(DLG_LOCAL_TYPE); }

void CStateLocalType::Open() { engine::IGuiEngine::Current()->OpenDialog(DLG_LOCAL_TYPE, S4R_LocalTypeDialogProc); }

bool CStateLocalType::Run()
{
    RenderMenu(CStateLocalType::RenderInit(), CStateLocalType::LastRender());
    return true;
}

bool CStateLocalType::HandleEvent(const CEvn_Event *ev)
{
    GameStateFactory next;
    switch (ev->type) {
    case EV_KEY_D:
        if (ev->wParam == VK_ESC)
            S4R_SendCommand(CMD_LT_BACK);
        return true;
    case CMD_LT_CAMPAIGN_DARK: next = &::game::states::campaigns::CStateCampaignDark::Create; break;
    case CMD_LT_CAMPAIGN_3X3:  next = &::game::states::campaigns::CStateCampaign3X3::Create; break;
    case CMD_LT_FREE_GAME:     next = &::game::states::lobby::CStateLobbyMapSettings::Create; break;
    case CMD_LT_BACK:          next = &::game::states::menus::CStateMainMenu::Create; break;
    default:
        return false;
    }
    /* leaving: save a changed AI level */
    if (::game::CGameSettings::ChosenAILevel() != ::game::CGameSettings::ConfiguredAILevel()) {
        ::game::CGameSettings::ConfiguredAILevel() = ::game::CGameSettings::ChosenAILevel();
        S4R_SaveGameSettings();
    }
    S4R_Log("single player command 0x%X", ev->type);
    if (ev->type == CMD_LT_BACK)
        CGameStateHandler::PushStateInlined(next, 0);
    else
        CGameStateHandler::PushState(next, 0);
    ::game::CGameStateHandler::StateListChanged() = 1;
    return true;
}

void CC_CDECL S4R_InitLocalTypeDialog()
{
    if (!resources::CTextManager::Current())
        return;
    engine::IGuiEngine::Current()->SetText(DLG_LOCAL_TYPE, 0x965, resources::CTextManager::Current()->GetText(0x378));
    engine::IGuiEngine::Current()->SetText(DLG_LOCAL_TYPE, 0x962, resources::CTextManager::Current()->GetText(0x817));
    engine::IGuiEngine::Current()->ResetRadioGroup(DLG_LOCAL_TYPE, 0x96E);
    engine::IGuiEngine::Current()->SelectControl(DLG_LOCAL_TYPE, ::game::CGameSettings::ChosenAILevel() ? 0x96E : 0x96D, true);
}

bool CC_CDECL S4R_LocalTypeDialogProc(int event, int ctrl, int param)
{
    if (!engine::IEventEngine::Current())
        return false;
    switch (event) {
    case GUI_EVENT_OPEN:        S4R_InitLocalTypeDialog(); break;
    case GUI_EVENT_HOVER:       S4R_GuiSound(ctrl & 0x10000 ? 1 : 0); break;
    case GUI_EVENT_TOOLTIP:     SetTooltip(param); break;
    case GUI_EVENT_TOOLTIP_EXT: SetTooltipExt(param); break;
    case GUI_EVENT_CLICK:
        switch (ctrl & 0xFFFF) {
        case 0x960: S4R_GuiSound(2); S4R_SendCommand(CMD_LT_CAMPAIGN_DARK); break;
        case 0x961: S4R_GuiSound(2); S4R_SendCommand(CMD_LT_CAMPAIGN_3X3); break;
        case 0x963: S4R_GuiSound(2); S4R_SendCommand(CMD_LT_BACK); break;
        case 0x964: S4R_GuiSound(2); S4R_SendCommand(CMD_LT_FREE_GAME); break;
        case 0x96D: S4R_GuiSound(2); ::game::CGameSettings::ChosenAILevel() = 0; break; /* AI level radio buttons */
        case 0x96E: S4R_GuiSound(2); ::game::CGameSettings::ChosenAILevel() = 1; break;
        }
        break;
    }
    return true;
}

S4R_STATE_THUNKS(CStateLocalType)
