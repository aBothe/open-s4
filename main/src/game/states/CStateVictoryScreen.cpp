/**
 * @file CStateVictoryScreen.cpp
 * @brief CStateVictoryScreen
 * @details
 *   CStateVictoryScreen, the screen after a won mission (dialog 0xC)
 *
 */

/*
 * CStateVictoryScreen.cpp - CStateVictoryScreen, the screen after a won mission (dialog 0xC)
 */
#include "s4.h"
#include "engine/IGfxEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/states/MenuStateCommon.hpp"
#include "engine/IEventEngine.hpp"
#include "game/states/CGameState.hpp"
#include "game/states/CStateVictoryScreen.hpp"

using engine::CEvn_Event;
using ::game::states::CGameState;
using ::game::states::menus::CStateVictoryScreen;

#define DLG_VICTORY            0x0C
#define VictoryDialogProc      ((GuiDialogProc)0x00540B80) /* original */
#define g_victoryParam         GAME_VAR(int, 0x007B8950)   /* the parameter the state was created with */
#define g_victoryRenderInit    GAME_VAR(uint8_t, 0x007B8956)
#define g_victoryLastRender    GAME_VAR(DWORD, 0x007B8958)

/* 0x4DD7F0 */
CGameState *CC_CDECL CStateVictoryScreen::Create(int param) { return new CStateVictoryScreen(param); }

/* 0x4DD850 */
CStateVictoryScreen::CStateVictoryScreen(int param)
{
    /* the game's vtable 0x005DA578 replaces the compiled one: the game's dynamic_cast reads the RTTI locator at vptr[-1] (see CStateMDRandomMapParameters) */
    *(void **)this = (void *)0x005DA578;
    g_victoryParam = param;
    SetGuiModeIfNeeded();
    Open();
    engine::IGfxEngine::Current()->SetCursorShape(true, 0);
    engine::IGuiEngine::Current()->EnableEventInput(false);
}

/* 0x4DD900 */
CStateVictoryScreen::~CStateVictoryScreen()
{
    engine::IGuiEngine::Current()->EnableEventInput(true);
    engine::IGuiEngine::Current()->CloseDialog(DLG_VICTORY);
}

/* 0x4DDA00 */
void CStateVictoryScreen::Open() { S4R_OpenStartScreensWith(DLG_VICTORY, VictoryDialogProc); }

/* 0x4DDCA0, a copy of 0x4D6050 for dialog 0xC */
bool CStateVictoryScreen::CreateGui(void *guiSet) { return S4R_CreateGuiEngineWith(guiSet, DLG_VICTORY, VictoryDialogProc); }

/* 0x4DD990 */
bool CStateVictoryScreen::Run()
{
    RenderMenu(g_victoryRenderInit, g_victoryLastRender);
    return true;
}

/* 0x4DD960: a mouse click (events 8, 0xA) or a key (0xB) ends the screen */
bool CStateVictoryScreen::HandleEvent(const CEvn_Event *ev)
{
    if (ev->type == 8 || ev->type == 0x0A || ev->type == 0x0B) {
        g_stateListChanged = 1;
        return true;
    }
    return false;
}

S4R_STATE_THUNKS(CStateVictoryScreen)
bool CC_THISCALL S4R_CStateVictoryScreen_CreateGui(CStateVictoryScreen *self, void *guiSet) { return self->CreateGui(guiSet); }
