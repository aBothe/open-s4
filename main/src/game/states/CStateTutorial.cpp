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
#include "game/states/CStateMainMenu.hpp"
#include "game/states/CStateMessageBox.hpp"
#include "BBSupportImports.h"
#include "msvc6_crt.h"

using engine::CEvn_Event;
using ::game::CGameSettings;
using ::game::states::CGameState;
using ::game::CGameStateHandler;
using ::game::states::menus::CStateTutorial;
using msvc6::MsvcString;

#define DLG_TUTORIAL           0x0B
#define TutorialDialogProc     ((GuiDialogProc)0x005433B0) /* original */
#define CMD_TUTORIAL_START     0x68 /* wParam = the tutorial, 0-based */
#define CMD_TUTORIAL_BACK      0x69
#define CMD_TUTORIAL_CLOSE_ERR 0x72

/* 0x4DD060 */
CGameState *CC_CDECL CStateTutorial::Create(int param) { return new CStateTutorial(param); }

/* 0x4DD0C0 */
CStateTutorial::CStateTutorial(int)
{
    /* the game's vtable 0x005DA494 replaces the compiled one: the game's dynamic_cast reads the RTTI locator at vptr[-1] (see CStateMDRandomMapParameters) */
    *(void **)this = (void *)0x005DA494;
    SetGuiModeIfNeeded();
    CStateTutorial::Tutorial7B8940() = 9;
    CStateTutorial::Tutorial7B8944() = CStateTutorial::Cfg7B8C60();
    Open();
}

/* 0x4DD160 */
CStateTutorial::~CStateTutorial() { engine::IGuiEngine::Current()->CloseDialog(DLG_TUTORIAL); }

/* 0x4DD750 */
void CStateTutorial::Open() { engine::IGuiEngine::Current()->OpenDialog(DLG_TUTORIAL, TutorialDialogProc); }

/* text id and control of each text of dialog 0xB, in the order of the original (0x5431F0); control 0xAED has no text */
static const int kTutorialDialogTexts[][2] = {
    {0x835, 0xAEC}, {0x82B, 0xAEE}, {0x82C, 0xAEF}, {0x82D, 0xAF0}, {0x82E, 0xAF1}, {0x82F, 0xAF2}, {0x830, 0xAF3},
    {0x831, 0xAF4}, {0x832, 0xAF5}, {0x833, 0xAF6}, {0x829, 0xAF7}, {0x82A, 0xAF8}, {0x834, 0xAF9},
};

/* 0x5431F0 (cdecl, no arguments; ret 0): the texts of the tutorial dialog. Nothing is done when the text manager is missing. */
void CC_CDECL CStateTutorial::FillDialogTexts()
{
    if (resources::CTextManager::Current() == NULL)
        return;
    for (const auto &entry : kTutorialDialogTexts) {
        const char *text = resources::CTextManager::Current()->GetText(entry[0]);
        engine::IGuiEngine::Current()->SetText(DLG_TUTORIAL, entry[1], text);
    }
}

/* 0x4DD6E0 */
bool CStateTutorial::Run()
{
    RenderMenu(CStateTutorial::RenderInit(), CStateTutorial::LastRender());
    return true;
}

/* the error dialog with the text 0x966 instead of the tutorial list */
static void ShowTutorialError()
{
    const char *text = resources::CTextManager::Current()->GetText(0x966);
    MSVCP60_Assign(::game::SErrorDialogText::Text(), text, (unsigned)strlen(text));
    engine::IGuiEngine::Current()->CloseDialog(DLG_TUTORIAL);
    engine::IGuiEngine::Current()->OpenDialog(DLG_ERROR, MainScreenErrorDialogProc);
}

/* command 0x68: load "tutorial map index + 1" into new game settings and start the game */
bool CStateTutorial::StartTutorial(int index)
{
    char path[0xF0];
    crt_sprintf(path, CStateTutorial::MapFormat()->CStr(), index + 1);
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
        CGameStateHandler::PushStateInlined(&::game::states::menus::CStateMessageBox::Create, 0x95E);
        ::game::CGameStateHandler::StateListChanged() = 1;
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
    ::game::CGameStateHandler::StateListChanged() = 1;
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
        CGameStateHandler::PushStateInlined(&::game::states::menus::CStateMainMenu::Create, 0);
        ::game::CGameStateHandler::StateListChanged() = 1;
        return true;
    case CMD_TUTORIAL_CLOSE_ERR:
        engine::IGuiEngine::Current()->CloseDialog(DLG_ERROR);
        Open();
        return true;
    }
    return false;
}

S4R_STATE_THUNKS(CStateTutorial)
