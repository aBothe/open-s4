/**
 * @file CStateGame_SetupGui.cpp
 * @brief CStateGame: builds the in-game GUI (0x4C6F10, thiscall, one stack argument, ret 4, returns true)
 * @details
 *   The listing, in order:
 *   1. If the GUI engine (0xA32A0C) exists, ReleaseGuiObjects (0x4C6430).
 *   2. game_new(1) for the GUI engine (IGuiEngine has no data), its constructor, stored in 0xA32A0C, then Init with the GFX engine
 *      (0xA32A08), the GFX manager (0xA32A1C), the argument as the GUI set, dialog 0, the dialog procedure 0x563590 and the
 *      language (0x7B8D48).
 *   3. The screen origin (ClientToScreen of the main window, from 0,0) and the window rectangle (GetWindowRect when the
 *      fullscreen flag 0x7B8D98 is set, else GetClientRect); the engine is resized to origin.x, origin.y, rect.right, rect.bottom.
 *   4. netGame = the CGameType at +0x20 has type 4 (0x5839F0). game_new(0x54) for the GUI event handler, its constructor
 *      (0x55F7A0) with netGame (only its low byte is read), stored in 0xA32A30, registered with the event engine (0xA32A10).
 *   5. The rectangle's first two fields are set to the origin; event 0x272 with wParam = the rectangle and lParam 0 goes to
 *      the event engine. The event's extra word is the engine's current handle, as the CEvn_Event constructor sets it.
 *   The EH frame frees the block being built when an exception unwinds: the GUI engine's block (state 0) or the event
 *   handler's block (state 1). After the event is sent (state 2) nothing is freed.
 *   The dialog procedure is S4R_Main_MessageProc (0x563590, game/states/dialogproc/MainMessageProc.cpp); it is
 *   ported from the listing and not checked against the game.
 */

/* CStateGame_SetupGui.cpp - CStateGame::SetupGui, the in-game GUI set-up */
#include "msvc6.h"
#include "msvc6_heap.h"
#include "engine/GuiDialog.hpp"
#include "game/states/dialogproc/MessageProcs.hpp"
#include "CGuiEventHandler.hpp"
#include "util/SAppGlobals.hpp"
#include "util/GameHeap.hpp"
#include "engine/IGuiEngine.hpp"
#include "engine/IGfxEngine.hpp"
#include "engine/IEventEngine.hpp"
#include "resources/CGfxManager.hpp"
#include "config/CConfigManager.hpp"
#include "game/CGameType.hpp"
#include "game/states/CStateGame.hpp"
#include "engine/gfxengine/opengl/VirtualScreen.hpp"

using engine::gfxengine::opengl::VirtualScreen;

namespace game::states::game {

/* 0x4C6F10 (thiscall, one stack argument: the GUI set; ret 4; returns true). */
bool CStateGame::SetupGui(void *guiSet)
{
    if (engine::IGuiEngine::Current() != nullptr)
        ReleaseGuiObjects();

    int   state = 0;       /* the EH state of the original ([esp+0x44]) */
    void *pending = nullptr; /* the block the unwind action frees (states 0 and 1) */
    try {
        /* 1. the GUI engine: game_new(1), constructor, Init */
        void *mem = game_new(1); /* IGuiEngine has no data members */
        pending = mem;
        engine::IGuiEngine *gui = mem ? engine::IGuiEngine::Construct(mem) : nullptr;
        engine::IGuiEngine::Current() = gui;
        gui->Init(engine::IGfxEngine::Current(), resources::CGfxManager::Current(), guiSet, engine::GuiDialog::Dialog00,
                  S4R_Main_MessageProc, ::config::CConfigManager::Language());

        /* 2. the screen origin and the window rectangle */
        POINT origin = {0, 0};
        RECT  rc;
        VirtualScreen::ClientToScreen(util::SAppGlobals::MainWindow(), &origin);
        if (::config::CConfigManager::Fullscreen())
            VirtualScreen::GetWindowRect(util::SAppGlobals::MainWindow(), &rc);
        else
            VirtualScreen::GetClientRect(util::SAppGlobals::MainWindow(), &rc);
        engine::IGuiEngine::Current()->Resize(origin.x, origin.y, rc.right, rc.bottom);

        /* 3. the GUI event handler; the test on the object at +0x20 (0x5839F0) is the type 4 check */
        const bool netGame = reinterpret_cast<::game::CGameType *>(Session20())->IsType4();
        state = 1;
        void *block = game_new(sizeof(CGuiEventHandler));
        pending = block;
        CGuiEventHandler *handler = block ? ::new (block) CGuiEventHandler(netGame ? 1 : 0) : nullptr;
        CGuiEventHandler::Current() = handler;
        engine::IEventEngine::Current()->RegisterHandle(handler);

        /* 4. event 0x272 with the screen rectangle: left and top become the origin */
        rc.left = origin.x;
        rc.top = origin.y;
        state = 2;
        engine::CEvn_Event ev(0x272, (unsigned)(uintptr_t)&rc, 0);
        engine::IEventEngine::Current()->SendAMessage(ev);
        return true;
    } catch (...) {
        if (state < 2 && pending != nullptr)
            util::Free(pending); /* unwind action of the original (0x5B77B0 / 0x5B77BB: game_delete of the block) */
        throw;
    }
}

} /* namespace game::states::game */

/* 0x4c6f10 (hook entry; thiscall, one stack argument, ret 4) */
bool CC_THISCALL S4R_CStateGame_SetupGui(::game::states::game::CStateGame *self, void *guiSet)
{
    bool r = self->SetupGui(guiSet);
    S4R_NO_TAIL_JUMP();
    return r;
}
