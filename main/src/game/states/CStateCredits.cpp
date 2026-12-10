/*
 * CStateCredits.cpp - CStateCredits, the credits: four dialogs scrolling over the music of the menus
 */
#include "s4.h"
#include "engine/IEventEngine.hpp"
#include "game/states/CGameState.hpp"
#include "game/CGameStateHandler.hpp"
#include "game/states/CStateCredits.hpp"

using engine::CEvn_Event;
using game::states::CGameState;
using game::CGameStateHandler;
using game::states::CStateCredits;

#define DLG_CREDITS_1 0x0E /* dialog procedures: original (the scrolling credits) */
#define DLG_CREDITS_2 0x0F
#define DLG_CREDITS_3 0x10
#define DLG_CREDITS_4 0x11
#define CreditsDialogProc1 ((GuiDialogProc)0x00534DE0)
#define CreditsDialogProc2 ((GuiDialogProc)0x00534A70)
#define CreditsDialogProc3 ((GuiDialogProc)0x00534A80)
#define CreditsDialogProc4 ((GuiDialogProc)0x00534A90)
#define FUN_00534cb0_Credits_Scroll ((void (CC_CDECL *)(void))0x00534CB0)

#define EV_KEY_B       0x0B /* keyboard events: wParam = virtual key */
#define CMD_CREDITS_END 0x6D
#define g_creditsFrameDrawn GAME_VAR(uint8_t, 0x007B4570) /* a frame is rendered and waits to be shown */
#define g_creditsLastShow   GAME_VAR(DWORD, 0x007B456C)   /* the time its show may be repeated */

/* 0x4C3270 */
CGameState *CC_CDECL CStateCredits::Create(int param) { return new CStateCredits(param); }

/* 0x4C32D0 */
CStateCredits::CStateCredits(int)
{
    if (!g_pGfxEngine || !g_pGfxEngine->IsGuiMode())
        S4R_SetGuiGfxMode(-1);
    Open();
    g_pGuiEngine->EnableEventInput(false);
}

/* 0x4C3370: the GUI takes input again, the music stops and the four dialogs close */
CStateCredits::~CStateCredits()
{
    g_pGuiEngine->EnableEventInput(true);
    if (g_pMusic)
        g_pMusic->StopMusic();
    g_pGuiEngine->CloseDialog(DLG_CREDITS_2);
    g_pGuiEngine->CloseDialog(DLG_CREDITS_3);
    g_pGuiEngine->CloseDialog(DLG_CREDITS_4);
    g_pGuiEngine->CloseDialog(DLG_CREDITS_1);
}

/* 0x4C3690: the credits' music and the dialogs */
void CStateCredits::Open()
{
    if (g_pMusic) {
        g_pMusic->StopMusic();
        g_pMusic->PlayMusic(5, 5, NULL);
    }
    g_pGuiEngine->OpenDialog(DLG_CREDITS_1, CreditsDialogProc1);
    g_pGuiEngine->OpenDialog(DLG_CREDITS_4, CreditsDialogProc4);
    g_pGuiEngine->OpenDialog(DLG_CREDITS_3, CreditsDialogProc3);
    g_pGuiEngine->OpenDialog(DLG_CREDITS_2, CreditsDialogProc2);
}

/* 0x4C3620: render a frame (after the scroll step) and show it at most every 15 ms */
bool CStateCredits::Run()
{
    if (!g_creditsFrameDrawn) {
        FUN_00534cb0_Credits_Scroll();
        g_pGuiEngine->RenderGui();
        g_pGfxEngine->RenderFrame(false, false);
        g_creditsFrameDrawn = 1;
    }
    DWORD now = timeGetTime();
    if (g_creditsFrameDrawn && (int)g_creditsLastShow < (int)now) {
        g_creditsLastShow = now + 15;
        g_pGfxEngine->ShowFrame();
        g_creditsFrameDrawn = 0;
    }
    return true;
}

/* 0x4C3410: events 8 and 0xA (mouse), and the Esc key (event 0xB) end the credits; command 0x6D goes back to
   the main menu */
bool CStateCredits::HandleEvent(const CEvn_Event *ev)
{
    switch (ev->type) {
    case 8:
    case 0x0A: {
        CEvn_Event end(CMD_CREDITS_END, 0, 0);
        g_pEventEngine->SendAMessage(end);
        return true;
    }
    case EV_KEY_B:
        if ((ev->wParam & 0xFFFF) != 0x1B)
            return false;
        {
            CEvn_Event end(CMD_CREDITS_END, 0, 0);
            g_pEventEngine->SendAMessage(end);
        }
        return true;
    case CMD_CREDITS_END:
        CGameStateHandler::PushStateInlined(STATE_MAIN_MENU, 0);
        g_stateListChanged = 1;
        return true;
    }
    return false;
}

S4R_STATE_THUNKS(CStateCredits)
