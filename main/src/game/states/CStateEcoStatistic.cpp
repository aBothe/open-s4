/**
 * @file CStateEcoStatistic.cpp
 * @brief CStateEcoStatistic
 * @details
 *   CStateEcoStatistic, the statistics of an economy game after the end (dialog 0x16, procedure 0x542C60 original; state factory 0x4C3780, vtable 0x5D8DE4): the GUI and the Esc keys (bug 11), a frame at most every 30 ms. Checked: the build, the main menu start (659 of 659 hooks installed); the screen itself was not reached (needs an economy game to end).
 */

/*
 * CStateEcoStatistic.cpp - CStateEcoStatistic, the statistics of an economy game (dialog 0x16)
 */
#include "s4.h"
#include "engine/IGfxEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/states/MenuStateCommon.hpp"
#include "engine/IEventEngine.hpp"
#include "game/states/CGameState.hpp"
#include "game/states/CStateEcoStatistic.hpp"

using engine::CEvn_Event;
using ::game::states::CGameState;
using ::game::states::menus::CStateEcoStatistic;

#define DLG_ECO_STATISTIC      0x16
#define EcoStatisticDialogProc ((GuiDialogProc)0x00542C60) /* original */
#define CMD_ECO_ESC            0x5D /* what Esc as key 0x0B sends; no case of this state handles it */
#define CMD_ECO_CLOSE          0x77 /* Esc as key 0x0D; the state list goes on */
#define g_ecoRenderInit        GAME_VAR(uint8_t, 0x007B457C) /* bit 0: the last render time is set */
#define g_ecoLastRender        GAME_VAR(DWORD, 0x007B4578)

/* 0x4C3780 */
CGameState *CC_CDECL CStateEcoStatistic::Create(int param) { return new CStateEcoStatistic(param); }

/* 0x4C37E0: the parameter is not used */
CStateEcoStatistic::CStateEcoStatistic(int)
{
    /* the game's vtable 0x005D8DE4 replaces the compiled one: the game's dynamic_cast reads the RTTI locator at vptr[-1] (see CStateMDRandomMapParameters) */
    *(void **)this = (void *)0x005D8DE4;
    SetGuiModeIfNeeded();
    Open();
    engine::IGfxEngine::Current()->SetCursorShape(true, 0);
}

/* 0x4C3880 */
CStateEcoStatistic::~CStateEcoStatistic() { engine::IGuiEngine::Current()->CloseDialog(DLG_ECO_STATISTIC); }

/* 0x4C3A60: the GUI set is loaded once, then the GUI engine is created or the dialog opened */
void CStateEcoStatistic::Open() { S4R_OpenStartScreensWith(DLG_ECO_STATISTIC, EcoStatisticDialogProc); }

/* 0x4C3D00, a copy of 0x4D6050 for dialog 0x16 */
bool CStateEcoStatistic::CreateGui(void *guiSet)
{
    return S4R_CreateGuiEngineWith(guiSet, DLG_ECO_STATISTIC, EcoStatisticDialogProc);
}

/* 0x4C39F0: a frame at most every 30 ms (the first call starts the clock) */
bool CStateEcoStatistic::Run()
{
    if (!(g_ecoRenderInit & 1)) {
        g_ecoRenderInit |= 1;
        g_ecoLastRender = timeGetTime();
    }
    DWORD now = timeGetTime();
    if (g_ecoLastRender + 30 < now) {
        g_ecoLastRender = timeGetTime();
        engine::IGuiEngine::Current()->RenderGui();
        engine::IGfxEngine::Current()->RenderFrame(false, false);
        engine::IGfxEngine::Current()->ShowFrame();
    }
    return true;
}

/* 0x4C38D0 */
bool CStateEcoStatistic::HandleEvent(const CEvn_Event *ev)
{
    switch (ev->type) {
    case EV_KEY_B:
        if ((ev->wParam & 0xFFFF) != VK_ESC)
            return false;
        /* bug of the original kept: command 0x5D is not handled here, so Esc does nothing (see README) */
        S4R_SendCommand(CMD_ECO_ESC);
        return true;
    case EV_KEY_D:
        if (ev->wParam == VK_ESC)
            S4R_SendCommand(CMD_ECO_CLOSE);
        return true;
    case CMD_ECO_CLOSE: /* on to the next state in the list */
        g_stateListChanged = 1;
        return true;
    default:
        return false;
    }
}

S4R_STATE_THUNKS(CStateEcoStatistic)
bool CC_THISCALL S4R_CStateEcoStatistic_CreateGui(CStateEcoStatistic *self, void *guiSet) { return self->CreateGui(guiSet); }
