/**
 * @file CStateLoadType.cpp
 * @brief CGameStateHandler, CStateLoadType
 * @details
 *   CStateLoadType, the kind of save game (dialog 5)
 */

/*
 * CStateLoadType.cpp - CStateLoadType, the kind of save game (dialog 5)
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "game/states/StateFactories.hpp"
#include "game/savegame/LoadStateCommon.hpp"

#include "engine/IEventEngine.hpp"
#include "game/CGameStateHandler.hpp"

#include "engine/IGuiEngine.hpp"
#include "resources/CTextManager.hpp"
#include "game/savegame/CStateLoadType.hpp"
#include "game/savegame/CStateLoadGame.hpp"

using engine::CEvn_Event;
using ::game::CGameStateHandler;
using ::game::states::menus::CStateLoadType;
using ::game::states::CGameState;

CGameState *CC_CDECL CStateLoadType::Create(int param) { return new CStateLoadType(param); }

CStateLoadType::CStateLoadType(int)
{
    /* the game's vtable 0x005D9290 replaces the compiled one: the game's dynamic_cast reads the RTTI locator at vptr[-1] (see CStateMDRandomMapParameters) */
    *(void **)this = (void *)EXE_ADDRESS(0x005D9290);
    SetGuiModeIfNeeded();
    Open();
    S4R_Log("load type state created");
}

CStateLoadType::~CStateLoadType() { engine::IGuiEngine::Current()->CloseDialog(DLG_LOAD_TYPE); }

void CStateLoadType::Open() { engine::IGuiEngine::Current()->OpenDialog(DLG_LOAD_TYPE, S4R_LoadTypeDialogProc); }

bool CStateLoadType::Run()
{
    RenderMenu(::game::savegame::LoadMenuGlobals::TypeRenderInit(), ::game::savegame::LoadMenuGlobals::TypeLastRender());
    return true;
}

bool CStateLoadType::HandleEvent(const CEvn_Event *ev)
{
    switch (ev->type) {
    case EV_KEY_B:
        if ((ev->wParam & 0xFFFF) != VK_ESC)
            return false;
        S4R_SendCommand(CMD_LT_BACK);
        return true;
    case CMD_LT_KIND0: CGameStateHandler::PushState(STATE_LOAD_GAME, 0); break;
    case CMD_LT_SINGLE: CGameStateHandler::PushState(STATE_LOAD_GAME, 1); break;
    case CMD_LT_KIND1: CGameStateHandler::PushStateInlined(STATE_LOAD_GAME, 2); break;
    case CMD_LT_KIND2: CGameStateHandler::PushStateInlined(STATE_LOAD_GAME, 3); break;
    case CMD_LT_BACK: CGameStateHandler::PushStateInlined(STATE_MAIN_MENU, 0); break;
    default:
        return false;
    }
    ::game::CGameStateHandler::StateListChanged() = 1;
    return true;
}

/* 0x53c650 */
void CC_CDECL S4R_InitLoadTypeDialog()
{
    if (resources::CTextManager::Current())
        engine::IGuiEngine::Current()->SetText(DLG_LOAD_TYPE, 0x954, resources::CTextManager::Current()->GetText(TEXT_LOAD_TITLE));
}

/* 0x53c680 */
bool CC_CDECL S4R_LoadTypeDialogProc(int event, int ctrl, int param)
{
    if (!engine::IEventEngine::Current())
        return false;
    switch (event) {
    case GUI_EVENT_OPEN:        S4R_InitLoadTypeDialog(); break;
    case GUI_EVENT_HOVER:       S4R_GuiSound(ctrl & 0x10000 ? 1 : 0); break;
    case GUI_EVENT_TOOLTIP:     SetTooltip(param); break;
    case GUI_EVENT_TOOLTIP_EXT: SetTooltipExt(param); break;
    case GUI_EVENT_CLICK:
        switch (ctrl & 0xFFFF) {
        case 0x955: S4R_GuiSound(2); S4R_SendCommand(CMD_LT_BACK); break;
        case 0x956: S4R_GuiSound(2); S4R_SendCommand(CMD_LT_KIND1); break;
        case 0x957: S4R_GuiSound(2); S4R_SendCommand(CMD_LT_KIND2); break;
        case 0x95F: S4R_GuiSound(2); S4R_SendCommand(CMD_LT_SINGLE); break;
        }
        break;
    }
    return true;
}

S4R_STATE_THUNKS(CStateLoadType)
