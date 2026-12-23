/**
 * @file CStateTutorial.cpp
 * @brief CStateTutorial
 * @details
 *   CStateTutorial, the tutorial menu (dialog 0xB) and the start of a tutorial
 *
 */

/*
 * CStateTutorial.cpp - CStateTutorial, the tutorial menu (dialog 0xB); a chosen tutorial loads its map and
 * starts the game like a campaign mission
 */
#include "s4.h"
#include "engine/IGuiEngine.hpp"
#include "resources/CTextManager.hpp"
#include "engine/IGfxEngine.hpp"
#include "game/states/MenuStateCommon.hpp"
#include "engine/IEventEngine.hpp"
#include "game/CGameSettings.hpp"
#include "game/states/CGameState.hpp"
#include "game/CGameStateHandler.hpp"
#include "game/states/CStateTutorial.hpp"
#include "game/net/CNetGame.hpp"
#include "game/states/CStateBriefing.hpp"

using engine::CEvn_Event;
using ::game::CGameSettings;
using ::game::states::CGameState;
using ::game::CGameStateHandler;
using ::game::states::menus::CStateTutorial;
using msvc6::MsvcString;

#define crt_sprintf ((int (CC_CDECL *)(char *, const char *, ...))IAT_PTR(0x005C1780))
#define DLG_TUTORIAL           0x0B
#define TutorialDialogProc     ((GuiDialogProc)0x005433B0) /* original */
#define CMD_TUTORIAL_START     0x68 /* wParam = the tutorial, 0-based */
#define CMD_TUTORIAL_BACK      0x69
#define CMD_TUTORIAL_CLOSE_ERR 0x72
#define g_tutorialMapFormat    ((MsvcString *)0x007B8930) /* printf format of the tutorial maps' names */
#define g_tutorial7B8940       GAME_VAR(int, 0x007B8940)
#define g_tutorial7B8944       GAME_VAR(int, 0x007B8944)
#define g_cfg7B8C60            GAME_VAR(int, 0x007B8C60)
#define g_tutorialRenderInit   GAME_VAR(uint8_t, 0x007B894A)
#define g_tutorialLastRender   GAME_VAR(DWORD, 0x007B894C)

/* 0x4DD060 */
CGameState *CC_CDECL CStateTutorial::Create(int param) { return new CStateTutorial(param); }

/* 0x4DD0C0 */
CStateTutorial::CStateTutorial(int)
{
    /* the game's vtable 0x005DA494 replaces the compiled one: the game's dynamic_cast reads the RTTI locator at vptr[-1] (see CStateMDRandomMapParameters) */
    *(void **)this = (void *)0x005DA494;
    SetGuiModeIfNeeded();
    g_tutorial7B8940 = 9;
    g_tutorial7B8944 = g_cfg7B8C60;
    Open();
}

/* 0x4DD160 */
CStateTutorial::~CStateTutorial() { engine::IGuiEngine::Current()->CloseDialog(DLG_TUTORIAL); }

/* 0x4DD750 */
void CStateTutorial::Open() { engine::IGuiEngine::Current()->OpenDialog(DLG_TUTORIAL, TutorialDialogProc); }

/* 0x4DD6E0 */
bool CStateTutorial::Run()
{
    RenderMenu(g_tutorialRenderInit, g_tutorialLastRender);
    return true;
}

/* the error dialog with the text 0x966 instead of the tutorial list */
static void ShowTutorialError()
{
    const char *text = resources::CTextManager::Current()->GetText(0x966);
    MSVCP60_Assign(g_networkErrorText, text, (unsigned)strlen(text));
    engine::IGuiEngine::Current()->CloseDialog(DLG_TUTORIAL);
    engine::IGuiEngine::Current()->OpenDialog(DLG_ERROR, MainScreenErrorDialogProc);
}

/* command 0x68: load "tutorial map index + 1" into new game settings and start the game */
bool CStateTutorial::StartTutorial(int index)
{
    char path[0xF0];
    crt_sprintf(path, g_tutorialMapFormat->CStr(), index + 1);
    void *mem      = game_new(0x4C4);
    ::game::CGameSettings::Current() = mem ? new (mem) CGameSettings : NULL;

    MsvcString name;
    name.InitEmpty();
    name.Assign(path);
    /* the game settings are not deleted again when this fails (a leak of the original) */
    if (!::game::CGameSettings::Current()->LoadMap(name, 1, 0, 0, 1, 0, -1, -1, 0, 0)) {
        ShowTutorialError();
        BBSupportTracePrintF(3, "Tutorial Map '%s' not found!", path);
        return true;
    }
    char *gs = reinterpret_cast<char *>(::game::CGameSettings::Current());
    if (gs[0x360] == 1 || gs[0x361] == 1) {
        ShowTutorialError();
        BBSupportTracePrintF(3, "Tutorial Map '%s' is not a Release Map!", path);
        engine::IGfxEngine::Current()->SetCursorShape(true, 0);
        return true;
    }
    engine::IGfxEngine::Current()->SetCursorShape(true, 4);
    engine::IGuiEngine::Current()->EnableEventInput(false);
    if (!::game::states::campaigns::CStateBriefing::CopyGfx35To1()) {
        CGameStateHandler::PushStateInlined(STATE_MESSAGE, 0x95E);
        g_stateListChanged = 1;
        return true;
    }
    char *net = (char *)NewNetGame();
    gs        = reinterpret_cast<char *>(::game::CGameSettings::Current());
    *(int *)(gs + 0x58) = *(int *)(gs + 0x300);
    for (unsigned i = 0; i < *(unsigned *)(gs + 0x58); i++)
        ::game::CGameSettings::Current()->m_1a0[i] = 0;
    net = (char *)::game::net::CNetGame::Current();
    ::game::CGameSettings::Current()->m_address[0] = net[0xC] ? S4R_CGameHost_LocalAddress(reinterpret_cast<game::net::CGameHost *>(*(void **)(net + 8))) : 0x0100007F;
    ::game::CGameSettings::Current()->m_gameMode = 4;
    S4R_CNetGame_Start(::game::net::CNetGame::Current(), 1, 1, ::game::CGameSettings::Current()->m_sessionPlayerCount, NULL);
    CGameStateHandler::PushStateInlined(STATE_GAME, 0);
    g_stateListChanged = 1;
    return true;
}

/* 0x4DD1B0 */
bool CStateTutorial::HandleEvent(const CEvn_Event *ev)
{
    switch (ev->type) {
    case 0x0D:
        if (ev->wParam == 0x1B) {
            CEvn_Event back(CMD_TUTORIAL_BACK, 0, 0);
            engine::IEventEngine::Current()->SendAMessage(back);
        }
        return true;
    case CMD_TUTORIAL_START:
        return StartTutorial((int)ev->wParam);
    case CMD_TUTORIAL_BACK:
        CGameStateHandler::PushStateInlined(STATE_MAIN_MENU, 0);
        g_stateListChanged = 1;
        return true;
    case CMD_TUTORIAL_CLOSE_ERR:
        engine::IGuiEngine::Current()->CloseDialog(DLG_ERROR);
        Open();
        return true;
    }
    return false;
}

S4R_STATE_THUNKS(CStateTutorial)
