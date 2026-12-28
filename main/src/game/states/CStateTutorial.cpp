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
#include "engine/ExeImage.hpp"
#include "engine/ForBuild.hpp"
#include "s4.h"
#include "game/states/StateFactories.hpp"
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
#define CMD_TUTORIAL_START     0x68 /* wParam = the tutorial, 0-based */
#define CMD_TUTORIAL_BACK      0x69
#define CMD_TUTORIAL_CLOSE_ERR 0x72
#define CTRL_TUTORIAL_BACK        engine::ForBuild(0xAED, 0xAEC)  /* the back button; the tutorials 0..11 follow it */
#define CTRL_TUTORIAL_FIRST       engine::ForBuild(0xAEE, 0xAED)
#define CTRL_TUTORIAL_LAST        engine::ForBuild(0xAF9, 0xAF8)
#define CTRL_TUTORIAL_DESCRIPTION engine::ForBuild(0xB03, 0xB02)  /* the description text of the chosen tutorial */

/* 0x4DD060 */
CGameState *CC_CDECL CStateTutorial::Create(int param) { return new CStateTutorial(param); }

/* 0x4DD0C0 */
CStateTutorial::CStateTutorial(int)
{
    /* the game's vtable 0x005DA494 replaces the compiled one: the game's dynamic_cast reads the RTTI locator at vptr[-1] (see CStateMDRandomMapParameters) */
    *(void **)this = (void *)EXE_ADDRESS(0x005DA494);
    SetGuiModeIfNeeded();
    CStateTutorial::Tutorial7B8940() = 9;
    CStateTutorial::Tutorial7B8944() = CStateTutorial::Cfg7B8C60();
    Open();
}

/* 0x4DD160 */
CStateTutorial::~CStateTutorial() { engine::IGuiEngine::Current()->CloseDialog(DLG_TUTORIAL); }

/* 0x4DD750 */
void CStateTutorial::Open() { engine::IGuiEngine::Current()->OpenDialog(DLG_TUTORIAL, S4R_CStateTutorial_DialogProc); }

/* 0x5431F0 (cdecl, no arguments; ret 0): the texts of the tutorial dialog. Nothing is done when the text manager is missing.
 * The table holds the text id and the control of each text, in the order of the original; control 0xAED has no text. It is a local
 * because the build is only known at run time (engine::ForBuild). */
void CC_CDECL CStateTutorial::FillDialogTexts()
{
    if (resources::CTextManager::Current() == NULL)
        return;
    const int kTutorialDialogTexts[][2] = {
        {0x835, engine::ForBuild(0xAEC, 0xAEB)}, {0x82B, engine::ForBuild(0xAEE, 0xAED)}, {0x82C, engine::ForBuild(0xAEF, 0xAEE)},
        {0x82D, engine::ForBuild(0xAF0, 0xAEF)}, {0x82E, engine::ForBuild(0xAF1, 0xAF0)}, {0x82F, engine::ForBuild(0xAF2, 0xAF1)},
        {0x830, engine::ForBuild(0xAF3, 0xAF2)}, {0x831, engine::ForBuild(0xAF4, 0xAF3)}, {0x832, engine::ForBuild(0xAF5, 0xAF4)},
        {0x833, engine::ForBuild(0xAF6, 0xAF5)}, {0x829, engine::ForBuild(0xAF7, 0xAF6)}, {0x82A, engine::ForBuild(0xAF8, 0xAF7)},
        {0x834, engine::ForBuild(0xAF9, 0xAF8)},
    };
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
        engine::IGfxEngine::Current()->SetCursorShape(true, engine::CursorShape::Arrow);
        return true;
    }
    engine::IGfxEngine::Current()->SetCursorShape(true, engine::CursorShape::Hourglass);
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
    ::game::CGameSettings::Current()->m_address[0] = net[0xC] ? S4R_CGameHost_LocalAddress(reinterpret_cast<::game::net::CGameHost *>(*(void **)(net + 8))) : 0x0100007F;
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

/* the description texts of the tutorials 0..11 (controls 0xAEE..0xAF9), the case of the listing 0x5434E0 table */
static const int kTutorialDescriptionTextIds[] = {
    0x820, 0x821, 0x822, 0x823, 0x824, 0x825, 0x826, 0x827, 0x828, 0x81D, 0x81E, 0x81F,
};

/* 0x5433B0 (GuiDialogProc of dialog 0xB, cdecl, three arguments: event, ctrl, param; ret; returns al). Without the event engine
 * it returns false, otherwise true. Events: 0 the texts (0x5431F0); 1 GuiSound 1 when bit 16 of ctrl is set, else 0; 3 the back
 * button 0xAED sends command 0x69, the tutorials 0xAEE..0xAF9 send command 0x68 with wParam = control - 0xAEE, each after GuiSound 2;
 * 5 the description of the tutorial in control 0xAEE..0xAF9 is set to its text (0xB03); 6 the same control is cleared for
 * 0xAEE..0xAF9; 8 and 9 set the tooltip (or the extended one) to the text of param, -1 is blank. Every other event does nothing. */
bool CC_CDECL S4R_CStateTutorial_DialogProc(int event, int ctrl, int param)
{
    if (engine::IEventEngine::Current() == NULL)
        return false;
    const int id = ctrl & 0xFFFF;
    switch (event) {
    case 0:
        CStateTutorial::FillDialogTexts();
        break;
    case 1:
        S4R_GuiSound(((unsigned)ctrl & 0x10000) != 0 ? 1 : 0);
        break;
    case 3:
        if (id == CTRL_TUTORIAL_BACK) {
            S4R_GuiSound(2);
            CEvn_Event ev(CMD_TUTORIAL_BACK, 0, 0);
            engine::IEventEngine::Current()->SendAMessage(ev);
        } else if (id >= CTRL_TUTORIAL_FIRST && id <= CTRL_TUTORIAL_LAST) {
            S4R_GuiSound(2);
            CEvn_Event ev(CMD_TUTORIAL_START, id - CTRL_TUTORIAL_FIRST, 0);
            engine::IEventEngine::Current()->SendAMessage(ev);
        }
        break;
    case 5:
        if (id >= CTRL_TUTORIAL_FIRST && id <= CTRL_TUTORIAL_LAST) {
            const char *text = resources::CTextManager::Current()->GetText(kTutorialDescriptionTextIds[id - CTRL_TUTORIAL_FIRST]);
            engine::IGuiEngine::Current()->SetText(DLG_TUTORIAL, CTRL_TUTORIAL_DESCRIPTION, text);
        }
        break;
    case 6:
        if (id >= CTRL_TUTORIAL_FIRST && id <= CTRL_TUTORIAL_LAST)
            engine::IGuiEngine::Current()->SetText(DLG_TUTORIAL, CTRL_TUTORIAL_DESCRIPTION, engine::IGuiEngine::EmptyText());
        break;
    case 8:
        engine::IGuiEngine::Current()->SetTooltip(param == -1 ? engine::IGuiEngine::EmptyText() : resources::CTextManager::Current()->GetText(param));
        break;
    case 9:
        engine::IGuiEngine::Current()->SetTooltipExt(param == -1 ? engine::IGuiEngine::EmptyText() : resources::CTextManager::Current()->GetText(param));
        break;
    default:
        break;
    }
    return true;
}

S4R_STATE_THUNKS(CStateTutorial)
