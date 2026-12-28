/**
 * @file CStateAOSplash.cpp
 * @brief CStateAOSplash (0x4C06A0-0x4C0B80, vtable 0x5D8970)
 * @details
 *   the Add-On start screen (dialog 8 of GuiSetAOStartscreens, procedure 0x532AD0 original), shown after an Add-On campaign mission is won (pushed from CStateGame, 0x4C5ED2 / 0x4C5F33, with the campaign index). Esc stops the music and the sounds; event 0x1F57 ends it. Its use of the flag at 0xA0A530 is unknown. Checked: the build, checkrets (0 mismatches) and the normal start (681 of 681 hooks, main menu, normal exit). The splash itself was not reached: it needs an Add-On campaign mission won.
 */

/*
 * CStateAOSplash.cpp - CStateAOSplash, the Add-On start screen shown before the add-on's menus (dialog 8)
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "addons/SStartScreens.hpp"
#include "util/SAppGlobals.hpp"
#include "util/MessageBox.hpp"
#include "engine/IGfxEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "addons/CAddOn.hpp"
#include "resources/CSoundManager.hpp"
#include "game/states/MenuStateCommon.hpp"
#include "engine/IEventEngine.hpp"
#include "game/states/CGameState.hpp"
#include "game/states/CStateAOSplash.hpp"
#include "game/CGameStateHandler.hpp"
#include "game/CTextScroller.hpp"
#include "game/GuiRefreshAddOnPicture.hpp"
#include "msvc6_crt.h"

using engine::CEvn_Event;
using ::game::states::CGameState;
using ::game::states::addons::CStateAOSplash;

#define DLG_AO_SPLASH              8
#define EV_AO_SPLASH_END           0x1F57  /* ends the splash without the music being stopped */
#define CTRL_AO_SPLASH_UP          0x7D
#define CTRL_AO_SPLASH_DOWN        0x7E
#define CTRL_AO_SPLASH_OK          0x80

/* 0x4C06A0 */
CGameState *CC_CDECL CStateAOSplash::Create(int param) { return new CStateAOSplash(param); }

/* 0x4C0700 */
CStateAOSplash::CStateAOSplash(int param)
{
    /* the game's vtable 0x005D8970 replaces the compiled one: the game's dynamic_cast reads the RTTI locator at vptr[-1] (see CStateMDRandomMapParameters) */
    *(void **)this = (void *)EXE_ADDRESS(0x005D8970);
    SetGuiModeIfNeeded();
    ::GuiRefreshAddOnPicture::PictureIndex() = param;
    Open();
    engine::IGfxEngine::Current()->SetCursorShape(true, engine::CursorShape::Arrow);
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
        if (!CreateGui(::addons::SStartScreens::GuiSet())) {
            util::ShowMessage(util::SAppGlobals::MainWindow(), "Error initializing User Interface!\nFehler beim Erstellen des User Interfaces!",
                        "S4", MB_ICONWARNING);
            crt_exit(0);
        }
    } else {
        ::addons::CAddOn::Current()->ShowStartScreen(DLG_AO_SPLASH, (int)(uintptr_t)S4R_CStateAOSplash_DialogProc);
        engine::IGuiEngine::Current()->OpenDialog(DLG_AO_SPLASH, S4R_CStateAOSplash_DialogProc);
    }
}

/* 0x4C0B80, a copy of 0x4D6050 for dialog 8 */
bool CStateAOSplash::CreateGui(void *guiSet) { return S4R_CreateGuiEngineWith(guiSet, DLG_AO_SPLASH, S4R_CStateAOSplash_DialogProc); }

/* 0x4C0860: a frame at most every 30 ms (the first call starts the clock) */
bool CStateAOSplash::Run()
{
    if (!(CStateAOSplash::RenderInit() & 1)) {
        CStateAOSplash::RenderInit() |= 1;
        CStateAOSplash::LastRender() = timeGetTime();
    }
    DWORD now = timeGetTime();
    if (CStateAOSplash::LastRender() + 30 < now) {
        CStateAOSplash::LastRender() = timeGetTime();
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
        CStateAOSplash::EscFlag() = 0;
        resources::CSoundManager::Current()->StopMusic();
        resources::CSoundManager::Current()->StopSounds();
        ::game::CGameStateHandler::StateListChanged() = 1;
        return true;
    }
    if (ev->type == EV_AO_SPLASH_END) {
        ::game::CGameStateHandler::StateListChanged() = 1;
        return true;
    }
    return false;
}

/* 0x532AD0 (GuiDialogProc of dialog 8, cdecl, three arguments: event, ctrl, param; ret; returns al). Without the event engine
 * it returns false. Events: 0 the picture refresh (0x532740); 1 GuiSound 1 when bit 16 of param is set, else 0; 3 the buttons
 * of the text box: ctrl 0x7D scrolls up, 0x7E down, 0x80 (OK) plays GuiSound 2, sends event 0x1F57, clears the Esc flag and stops
 * the music and the sounds; 8 and 9 set the tooltip (or the extended one) to the text of param, -1 is blank; 10 the mouse wheel
 * in the high word of ctrl: > 0 scrolls up, < 0 down. Every other event returns true with nothing done. */
bool CC_CDECL S4R_CStateAOSplash_DialogProc(int event, int ctrl, int param)
{
    if (engine::IEventEngine::Current() == NULL)
        return false;
    switch (event) {
    case 0:
        S4R_RefreshAddOnPicture();
        break;
    case 1:
        S4R_GuiSound((param & 0x10000) != 0 ? 1 : 0);
        break;
    case 3:
        switch (ctrl & 0xFFFF) {
        case CTRL_AO_SPLASH_UP:
            ::game::CTextScroller::AddOnScroller().Up();
            break;
        case CTRL_AO_SPLASH_DOWN:
            ::game::CTextScroller::AddOnScroller().Down();
            break;
        case CTRL_AO_SPLASH_OK: {
            S4R_GuiSound(2);
            CEvn_Event ev(EV_AO_SPLASH_END, 0, 0);
            engine::IEventEngine::Current()->SendAMessage(ev);
            CStateAOSplash::EscFlag() = 0;
            resources::CSoundManager::Current()->StopMusic();
            resources::CSoundManager::Current()->StopSounds();
            break;
        }
        default:
            break;
        }
        break;
    case 8:
        SetTooltip(param);
        break;
    case 9:
        SetTooltipExt(param);
        break;
    case 10: {
        int16_t wheel = (int16_t)((unsigned)ctrl >> 16);
        if (wheel > 0)
            ::game::CTextScroller::AddOnScroller().Up();
        else if (wheel < 0)
            ::game::CTextScroller::AddOnScroller().Down();
        break;
    }
    default:
        break;
    }
    return true;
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

