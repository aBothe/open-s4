/**
 * @file CStateMessageBox.cpp
 * @brief CStateMessageBox
 * @details
 *   CStateMessageBox, a text in the error dialog (dialog 0x14)
 *
 */

/*
 * CStateMessageBox.cpp - CStateMessageBox, a text in the error dialog (dialog 0x14)
 */
#include "msvc6.h"
#include "game/states/CStateGame_InfoDialog.hpp"
#include "game/states/CStateMainMenu.hpp"
#include "resources/CTextManager.hpp"
#include "engine/IGfxEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/states/MenuStateCommon.hpp"
#include "engine/IEventEngine.hpp"
#include "game/states/CGameState.hpp"
#include "game/states/CStateMessageBox.hpp"
#include "game/CGameStateHandler.hpp"
#include "util/Log.hpp"

using engine::CEvn_Event;
using ::game::states::CGameState;
using ::game::states::menus::CStateMessageBox;

#define CMD_MSGBOX_CLOSE       0x72

/* 0x4DC020 */
CGameState *CC_CDECL CStateMessageBox::Create(int param) { return new CStateMessageBox(param); }

/* 0x4DC080: the text (a text id, or from 0xEFC up a pointer to the text) goes into the error dialog's string */
CStateMessageBox::CStateMessageBox(int param)
{
    SetGuiModeIfNeeded();
    const char *text = param >= 0xEFC ? (const char *)(uintptr_t)param : resources::CTextManager::Current()->GetText(param);
    (::game::SErrorDialogText::Text())->Assign(text, (unsigned)strlen(text));
    S4R_Log("error dialog: %s", text); /* test diagnostic: the in-game message box text goes to the log too */
    Open();
    engine::IGfxEngine::Current()->SetCursorShape(true, engine::CursorShape::Arrow);
}

/* 0x4DC260 */
CStateMessageBox::~CStateMessageBox() { engine::IGuiEngine::Current()->CloseDialog(DLG_ERROR); }

/* 0x4DC3F0 */
void CStateMessageBox::Open() { S4R_OpenStartScreensWith(DLG_ERROR, MainScreenErrorDialogProc); }

/* 0x4DC690, a copy of 0x4D6050 for dialog 0x14 */
bool CStateMessageBox::CreateGui(void *guiSet) { return S4R_CreateGuiEngineWith(guiSet, DLG_ERROR, MainScreenErrorDialogProc); }

/* 0x4DC380 */
bool CStateMessageBox::Run()
{
    RenderMenu(CStateMessageBox::RenderInit(), CStateMessageBox::LastRender());
    return true;
}

/* 0x4DC2B0: Esc or Space (event 0xB) send command 0x72, which ends the state */
bool CStateMessageBox::HandleEvent(const CEvn_Event *ev)
{
    if (ev->type == CMD_MSGBOX_CLOSE) {
        ::game::CGameStateHandler::StateListChanged() = 1;
        return true;
    }
    if (ev->type == 0x0B && ((ev->wParam & 0xFFFF) == 0x1B || (ev->wParam & 0xFFFF) == 0x20)) {
        CEvn_Event close(CMD_MSGBOX_CLOSE, 0, 0);
        engine::IEventEngine::Current()->SendAMessage(close);
        return true;
    }
    return false;
}

S4R_STATE_THUNKS(CStateMessageBox)
bool CC_THISCALL S4R_CStateMessageBox_CreateGui(CStateMessageBox *self, void *guiSet) { return self->CreateGui(guiSet); }
