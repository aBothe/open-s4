/**
 * @file CStateCredits.cpp
 * @brief CStateCredits
 * @details
 *   CStateCredits, the credits: four dialogs scrolling over the music of the menus
 *
 */

/*
 * CStateCredits.cpp - CStateCredits, the credits: four dialogs scrolling over the music of the menus
 */
#include "s4.h"
#include "engine/IGfxEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "resources/CSoundManager.hpp"
#include "engine/IEventEngine.hpp"
#include "game/states/CGameState.hpp"
#include "game/CGameStateHandler.hpp"
#include "game/states/CStateCredits.hpp"

using engine::CEvn_Event;
using ::game::states::CGameState;
using ::game::CGameStateHandler;
using ::game::states::menus::CStateCredits;

#define DLG_CREDITS_1 0x0E /* dialog procedures: original (the scrolling credits) */
#define DLG_CREDITS_2 0x0F
#define DLG_CREDITS_3 0x10
#define DLG_CREDITS_4 0x11
#define CreditsDialogProc1 ((GuiDialogProc)0x00534DE0)
#define CreditsDialogProc2 ((GuiDialogProc)&CStateCredits::DialogProc2)
#define CreditsDialogProc3 ((GuiDialogProc)&CStateCredits::DialogProc3)
#define CreditsDialogProc4 ((GuiDialogProc)&CStateCredits::DialogProc4)
#define FUN_00534cb0_Credits_Scroll ((void (CC_CDECL *)(void))0x00534CB0)
#define FUN_00534af0_Credits_Step   ((void (CC_CDECL *)(void))0x00534AF0) /* original: runs after the texts of dialog 0x11 are set */
#define g_creditsDialog4Reset       GAME_VAR(int32_t, 0x00A0AD3C)         /* set to -1 by dialog 0x11 (its name is not known) */

#define EV_KEY_B       0x0B /* keyboard events: wParam = virtual key */
#define CMD_CREDITS_END 0x6D
#define g_creditsFrameDrawn GAME_VAR(uint8_t, 0x007B4570) /* a frame is rendered and waits to be shown */
#define g_creditsLastShow   GAME_VAR(DWORD, 0x007B456C)   /* the time its show may be repeated */

/* 0x4C3270 */
CGameState *CC_CDECL CStateCredits::Create(int param) { return new CStateCredits(param); }

/* 0x4C32D0 */
CStateCredits::CStateCredits(int)
{
    /* the game's vtable 0x005D8D00 replaces the compiled one: the game's dynamic_cast reads the RTTI locator at vptr[-1] (see CStateMDRandomMapParameters) */
    *(void **)this = (void *)0x005D8D00;
    if (!engine::IGfxEngine::Current() || !engine::IGfxEngine::Current()->IsGuiMode())
        S4R_SetGuiGfxMode(-1);
    Open();
    engine::IGuiEngine::Current()->EnableEventInput(false);
}

/* 0x4C3370: the GUI takes input again, the music stops and the four dialogs close */
CStateCredits::~CStateCredits()
{
    engine::IGuiEngine::Current()->EnableEventInput(true);
    if (resources::CSoundManager::Current())
        resources::CSoundManager::Current()->StopMusic();
    engine::IGuiEngine::Current()->CloseDialog(DLG_CREDITS_2);
    engine::IGuiEngine::Current()->CloseDialog(DLG_CREDITS_3);
    engine::IGuiEngine::Current()->CloseDialog(DLG_CREDITS_4);
    engine::IGuiEngine::Current()->CloseDialog(DLG_CREDITS_1);
}

/* 0x4C3690: the credits' music and the dialogs */
void CStateCredits::Open()
{
    if (resources::CSoundManager::Current()) {
        resources::CSoundManager::Current()->StopMusic();
        resources::CSoundManager::Current()->PlayMusic(5, 5, NULL);
    }
    engine::IGuiEngine::Current()->OpenDialog(DLG_CREDITS_1, CreditsDialogProc1);
    engine::IGuiEngine::Current()->OpenDialog(DLG_CREDITS_4, CreditsDialogProc4);
    engine::IGuiEngine::Current()->OpenDialog(DLG_CREDITS_3, CreditsDialogProc3);
    engine::IGuiEngine::Current()->OpenDialog(DLG_CREDITS_2, CreditsDialogProc2);
}

/* 0x534A70 (cdecl, GuiDialogProc arguments, no cleanup; ret 0): mov al,1; ret: returns true */
bool CC_CDECL CStateCredits::DialogProc2(int, int, int)
{
    return true;
}

/* 0x534A80 (cdecl; ret 0): the same listing as 0x534A70 */
bool CC_CDECL CStateCredits::DialogProc3(int, int, int)
{
    return true;
}

/* 0x534A90 (cdecl, GuiDialogProc arguments, no cleanup; ret 0): eax = the event; when it is nonzero, mov al,1 and return
   (true). When it is 0, the texts of controls 0x81C and 0x81E of dialog 0x11 are set to the blank text at 0x62CC10 (the
   original's " ", the same bytes), the dword at 0xA0AD3C becomes -1, 0x534AF0 runs (original), and it returns true. */
bool CC_CDECL CStateCredits::DialogProc4(int event, int, int)
{
    if (event == 0) {
        engine::IGuiEngine::Current()->SetText(DLG_CREDITS_4, 0x81C, " ");
        engine::IGuiEngine::Current()->SetText(DLG_CREDITS_4, 0x81E, " ");
        g_creditsDialog4Reset = -1;
        FUN_00534af0_Credits_Step();
    }
    return true;
}

/* 0x4C3620: render a frame (after the scroll step) and show it at most every 15 ms */
bool CStateCredits::Run()
{
    if (!g_creditsFrameDrawn) {
        FUN_00534cb0_Credits_Scroll();
        engine::IGuiEngine::Current()->RenderGui();
        engine::IGfxEngine::Current()->RenderFrame(false, false);
        g_creditsFrameDrawn = 1;
    }
    DWORD now = timeGetTime();
    if (g_creditsFrameDrawn && (int)g_creditsLastShow < (int)now) {
        g_creditsLastShow = now + 15;
        engine::IGfxEngine::Current()->ShowFrame();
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
        engine::IEventEngine::Current()->SendAMessage(end);
        return true;
    }
    case EV_KEY_B:
        if ((ev->wParam & 0xFFFF) != 0x1B)
            return false;
        {
            CEvn_Event end(CMD_CREDITS_END, 0, 0);
            engine::IEventEngine::Current()->SendAMessage(end);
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

bool CC_CDECL S4R_CStateCredits_DialogProc2(int event, int ctrl, int param)
{
    const bool result = CStateCredits::DialogProc2(event, ctrl, param);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_CDECL S4R_CStateCredits_DialogProc3(int event, int ctrl, int param)
{
    const bool result = CStateCredits::DialogProc3(event, ctrl, param);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_CDECL S4R_CStateCredits_DialogProc4(int event, int ctrl, int param)
{
    const bool result = CStateCredits::DialogProc4(event, ctrl, param);
    S4R_NO_TAIL_JUMP();
    return result;
}
