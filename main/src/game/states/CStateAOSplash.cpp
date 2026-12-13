/**
 * @file CStateAOSplash.cpp
 * @brief CStateAOSplash (0x4C06A0-0x4C0B80, vtable 0x5D8970)
 * @details
 *   the Add-On start screen (dialog 8 of GuiSetAOStartscreens, procedure 0x532AD0 original), shown after an Add-On campaign mission is won (pushed from CStateGame, 0x4C5ED2 / 0x4C5F33, with the campaign index). Esc stops the music and the sounds; event 0x1F57 ends it. Its use of the flag at 0xA0A530 is unknown. Checked: the build, checkrets (0 mismatches) and the normal start (681 of 681 hooks, main menu, normal exit). The splash itself was not reached: it needs an Add-On campaign mission won.
 */

/*
 * CStateAOSplash.cpp - CStateAOSplash, the Add-On start screen shown before the add-on's menus (dialog 8)
 */
#include "s4.h"
#include "util/MessageBox.hpp"
#include "engine/IGfxEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "addons/CAddOn.hpp"
#include "resources/CSoundManager.hpp"
#include "game/states/MenuStateCommon.hpp"
#include "engine/IEventEngine.hpp"
#include "game/states/CGameState.hpp"
#include "game/states/CStateAOSplash.hpp"

using engine::CEvn_Event;
using ::game::states::CGameState;
using ::game::states::addons::CStateAOSplash;

#define DLG_AO_SPLASH              8
#define AOSplashDialogProc         ((GuiDialogProc)0x00532AD0) /* original */
#define g_aoSplashParam            GAME_VAR(int, 0x007B43CC)
#define g_aoSplashRenderInit       GAME_VAR(uint8_t, 0x007B43C4) /* bit 0: the last render time is set */
#define g_aoSplashLastRender       GAME_VAR(DWORD, 0x007B43C8)
#define g_aoSplashEscFlag          GAME_VAR(uint8_t, 0x00A0A530) /* cleared by Esc (its use is not known) */
#define EV_AO_SPLASH_END           0x1F57  /* ends the splash without the music being stopped */

/* 0x4C06A0 */
CGameState *CC_CDECL CStateAOSplash::Create(int param) { return new CStateAOSplash(param); }

/* 0x4C0700 */
CStateAOSplash::CStateAOSplash(int param)
{
    /* the game's vtable 0x005D8970 replaces the compiled one: the game's dynamic_cast reads the RTTI locator at vptr[-1] (see CStateMDRandomMapParameters) */
    *(void **)this = (void *)0x005D8970;
    SetGuiModeIfNeeded();
    g_aoSplashParam = param;
    Open();
    engine::IGfxEngine::Current()->SetCursorShape(true, 0);
}

/* 0x4C07A0 */
CStateAOSplash::~CStateAOSplash()
{
    engine::IGuiEngine::Current()->EnableEventInput(true);
    engine::IGuiEngine::Current()->CloseDialog(DLG_AO_SPLASH);
}

/* 0x4C08D0: the start screens' GUI set once; then the GUI engine is created, or the add-on shows its start screen
 * and the dialog is opened on the running engine */
void CStateAOSplash::Open()
{
    S4R_LoadStartScreensGuiSet();
    if (!engine::IGuiEngine::Current()) {
        if (!CreateGui(g_pStartScreensGuiSet)) {
            util::ShowMessage(g_hMainWnd, "Error initializing User Interface!\nFehler beim Erstellen des User Interfaces!",
                        "S4", MB_ICONWARNING);
            crt_exit(0);
        }
    } else {
        ::addons::CAddOn::Current()->ShowStartScreen(DLG_AO_SPLASH, (int)(uintptr_t)AOSplashDialogProc);
        engine::IGuiEngine::Current()->OpenDialog(DLG_AO_SPLASH, AOSplashDialogProc);
    }
}

/* 0x4C0B80, a copy of 0x4D6050 for dialog 8 */
bool CStateAOSplash::CreateGui(void *guiSet) { return S4R_CreateGuiEngineWith(guiSet, DLG_AO_SPLASH, AOSplashDialogProc); }

/* 0x4C0860: a frame at most every 30 ms (the first call starts the clock) */
bool CStateAOSplash::Run()
{
    if (!(g_aoSplashRenderInit & 1)) {
        g_aoSplashRenderInit |= 1;
        g_aoSplashLastRender = timeGetTime();
    }
    DWORD now = timeGetTime();
    if (g_aoSplashLastRender + 30 < now) {
        g_aoSplashLastRender = timeGetTime();
        engine::IGuiEngine::Current()->RenderGui();
        engine::IGfxEngine::Current()->RenderFrame(false, false);
        engine::IGfxEngine::Current()->ShowFrame();
    }
    return true;
}

/* 0x4C0800: Esc (key 0xB) stops the music and the sounds and ends the splash; event 0x1F57 ends it */
bool CStateAOSplash::HandleEvent(const CEvn_Event *ev)
{
    if (ev->type == EV_KEY_B) {
        if ((ev->wParam & 0xFFFF) != VK_ESC)
            return false;
        g_aoSplashEscFlag = 0;
        resources::CSoundManager::Current()->StopMusic();
        resources::CSoundManager::Current()->StopSounds();
        g_stateListChanged = 1;
        return true;
    }
    if (ev->type == EV_AO_SPLASH_END) {
        g_stateListChanged = 1;
        return true;
    }
    return false;
}

/* hook entry points: qualified calls with `this` in ECX, see CGameState.hpp */
CStateAOSplash *CC_THISCALL S4R_CStateAOSplash_ctor(CStateAOSplash *self, int param) { return new (self) CStateAOSplash(param); }
void CC_THISCALL S4R_CStateAOSplash_dtor(CStateAOSplash *self) { self->CStateAOSplash::~CStateAOSplash(); }
CStateAOSplash *CC_THISCALL S4R_CStateAOSplash_DeletingDtor(CStateAOSplash *self, int flags)
{
    self->CStateAOSplash::~CStateAOSplash();
    if (flags & 1)
        operator delete(self);
    return self;
}
bool CC_THISCALL S4R_CStateAOSplash_Run(CStateAOSplash *self) { return self->CStateAOSplash::Run(); }
bool CC_THISCALL S4R_CStateAOSplash_HandleEvent(CStateAOSplash *self, const CEvn_Event *ev) { return self->CStateAOSplash::HandleEvent(ev); }
void CC_THISCALL S4R_CStateAOSplash_Open(CStateAOSplash *self) { self->CStateAOSplash::Open(); }
bool CC_THISCALL S4R_CStateAOSplash_CreateGui(CStateAOSplash *self, void *guiSet) { return self->CreateGui(guiSet); }

