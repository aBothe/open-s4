/**
 * @file CGameStateHandler.cpp
 * @brief CGameStateHandler: Init, Shutdown, Cleanup and the main loop tick
 * @details
 *   CGameStateHandler::Init (0x4EADF0): engine start-up and the first game states; Shutdown, Cleanup and the main loop
 *   tick (0x4EAB90).
 */

/*
 * CGameStateHandler.cpp - CGameStateHandler: Init (engine start-up and first game states),
 * the main-loop tick that switches between game states, and the shutdown code.
 * The original keeps the handler's data in globals, so its members are static here.
 */
#include "s4.h"
#include "game/states/CStateGame.hpp"
#include "game/states/StateFactories.hpp"
#include "util/SAppGlobals.hpp"
#include "config/CConfigManager.hpp"
#include "addons/CMissionCD.hpp"
#include "addons/CAddOn.hpp"
#include "addons/CMissionCD2.hpp"
#include "addons/CMissionCD3.hpp"
#include "engine/ISoundEngine.hpp"
#include "engine/IGfxEngine.hpp"
#include "resources/CTextManager.hpp"
#include "game/states/CGameState.hpp"
#include "game/savegame/CStateLoadGame.hpp"
#include "addons/SStartScreens.hpp"
#include "engine/IGuiEngine.hpp"
#include "resources/CGfxManager.hpp"
#include "resources/CSoundManager.hpp"
#include "util/StaticRegistry.hpp"
#include "game/CSystemEventHandler.hpp"
#include "game/StateList.hpp"
#include "game/net/CNetGame.hpp"
#include "game/GameState.hpp"
using game::states::CGameState;
using game::states::menus::SaveEntry;
using engine::IGuiEngine;
using engine::IGfxEngine;
using resources::CGfxManager;
using resources::CSoundManager;
using util::RegistryHolder;
using util::S4R_RegistryHolder_Get;
using msvc6::CatchAllFrame;
#include "game/CGameStateHandler.hpp"
#include "game/CGameSettings.hpp"
#include "engine/IEventEngine.hpp"
using game::CGameStateHandler;
using game::CGameSettings;
using engine::CEvn_Event;

/* g_stateList.insert(g_stateList.end(), GameState{factory, param}) */
void CGameStateHandler::PushState(GameStateFactory factory, int param)
{
    GameState state = {factory, param};
    ::game::StateList::Instance().Insert(::game::StateList::Head(), &state);
}

/* std::list::insert(end(), state) as VC6 inlined it in some event handlers: the node is linked
 * before the list head and the element is copied in, then the size is incremented (the same as StateList::PushBack) */
void CGameStateHandler::PushStateInlined(GameStateFactory factory, int param)
{
    GameState state = {factory, param};
    ::game::StateList::Instance().PushBack(&state);
}

/* g_pEventEngine->SendAMessage(CEvn_Event(type, wParam, lParam)) */
void S4R_SendCommand(unsigned type, unsigned wParam, unsigned lParam)
{
    CEvn_Event ev(type, wParam, lParam);
    engine::IEventEngine::Current()->SendAMessage(ev);
}

/* std::string value = config["COMMANDLINE"][key] (default `def`); return value == compareTo */
static bool CommandLineStringEquals(const char *key, const char *def, const char *compareTo, bool compareAsString)
{
    msvc6::MsvcString defStr, cmpStr, value;
    bool       equal;

    if (compareAsString)
        cmpStr.Init(compareTo);
    defStr.Init(def);
    config::CConfigManager::Current()->GetString(&value, "COMMANDLINE", key, &defStr);
    equal = compareAsString ? MSVCP60_EqStr(&value, &cmpStr) : MSVCP60_EqCStr(&value, compareTo);
    value.Free();
    defStr.Free();
    if (compareAsString)
        cmpStr.Free();
    return equal;
}

/* 0x4eadf0 - CGameStateHandler::Init() */
bool CC_CDECL CGameStateHandler::Init()
{
    /* g_stateList.clear() */
    ::game::StateList::Instance().Erase(::game::StateList::Head()->next, ::game::StateList::Head());
    ::game::CGameStateHandler::StateListChanged() = 0;
    S4R_CreateTextManagerFromConfig();

    /* Leftovers of network test code: the results are computed but not used in the retail build. */
    (void)CommandLineStringEquals("nettest", "none", "host", false);
    (void)CommandLineStringEquals("nettest", "none", "client", false);
    (void)config::CConfigManager::Current()->GetInt("COMMANDLINE", "videoplay", 0);

    addons::CMissionCD::Current()  = S4R_NewMissionCD();
    addons::CAddOn::Current()      = S4R_NewAddOn();
    addons::CMissionCD2::Current() = S4R_NewMissionCD2();
    addons::CMissionCD3::Current() = S4R_NewMissionCD3();

    if (!S4R_InitGfxEngine()) {
        S4R_Trace("INIT GFX-ENGINE FAILED");
        return false;
    }
    S4R_Trace("INIT GFX-ENGINE COMPLETE");

    S4R_CountResolutions();
    S4R_Trace(S4R_InitSoundEngine() ? "INIT SOUND-ENGINE COMPLETE" : "INIT SOUND-ENGINE FAILED");

    if (!S4R_InitGfxManager()) {
        S4R_Trace("INIT GFX-MANAGER FAILED");
        return false;
    }
    S4R_Trace("INIT GFX-MANAGER COMPLETE");

    if (!S4R_InitRTCompiler()) {
        S4R_Trace("INIT GFX-RTCompiler FAILED");
        return false;
    }
    S4R_Trace("INIT GFX-RTCompiler COMPLETE");

    S4R_Trace(S4R_InitSoundManager() ? "INIT SOUND-MANAGER COMPLETE" : "INIT SOUND-MANAGER FAILED");

    /* system event handler (receives window/system events from the event engine) */
    void *handler = game_new(4);
    if (handler)
        handler = S4R_CSystemEventHandler_ctor((game::CSystemEventHandler *)handler);
    ::game::CSystemEventHandler::Current() = static_cast<::game::CSystemEventHandler *>(handler);
    engine::IEventEngine::Current()->RegisterHandle(handler);

    memset(::game::states::menus::CStateLoadGame::SaveTable(), 0, 1000 * sizeof(game::states::menus::SaveEntry *));
    game::states::menus::SaveListGlobals::Instance().info = 5;

    /* started as a network game: straight to the main menu */
    if (config::CConfigManager::Current()->GetInt("COMMANDLINE", "netgame", 0)) {
        PushState(STATE_MAIN_MENU, 5);
        ::game::CGameStateHandler::StateListChanged() = 1;
        return true;
    }

    /* normal start: startup screen, optional intro videos, main menu */
    if (CommandLineStringEquals("gamemode", "normal", "normal", true)) {
        /* test switch: S4REBUILD_LOAD=<name> loads a save at once (SaveLoader.cpp) */
        if (S4R_LoadSaveFromEnv())
            return true;
        /* test switch: S4REBUILD_MAP=<map file> starts the map and skips the menus (CStateBriefing.cpp) */
        if (S4R_StartMapFromEnv())
            return true;
        PushState(STATE_STARTUP, 0);
        ::game::CGameStateHandler::StateListChanged() = 1;
        if (::config::CConfigManager::PlayIntro() == 1) {
            PushState(STATE_VIDEO, 7);
            PushState(STATE_VIDEO, 1);
            PushState(STATE_VIDEO, 0);
        }
        /* test switch: S4REBUILD_MAP puts the mission's briefing in place of the main menu (CStateBriefing.cpp):
           the state list creates one state per change, so a state pushed behind the menu would never be created */
        int briefing;
        if (S4R_AutoStartBriefingParam(&briefing))
            PushState(STATE_BRIEFING, briefing);
        else
            PushState(STATE_MAIN_MENU, 0);
        return true;
    }

    /* any other "gamemode": start a game directly */
    void *game = game_new(0x4C4);
    if (game)
        game = new (game) CGameSettings;
    CGameSettings::Current() = (CGameSettings *)game;
    if (!PrepareDirectGameStart())
        return false;

    void *obj = game_new(0x18);
    if (obj)
        obj = S4R_CNetGame_ctor((game::net::CNetGame *)obj, false);
    game::net::CNetGame::Current() = static_cast<::game::net::CNetGame *>(obj);
    S4R_CNetGame_Start((game::net::CNetGame *)obj, 1, 1, CGameSettings::Current()->m_sessionPlayerCount, NULL);

    PushState(STATE_GAME, 0);
    ::game::CGameStateHandler::StateListChanged() = 1;
    timeBeginPeriod(1);
    S4R_Trace(" MAIN INIT COMPLETE (CGameStateHandler::Init) ");
    return true;
}

/* 0x4eb4c0 - tear down engines and game objects */
void CC_CDECL CGameStateHandler::Shutdown()
{
    if (engine::ISoundEngine::Current()) {
        CppDeleteObject(engine::ISoundEngine::Current(), 0);
        engine::ISoundEngine::Current() = NULL;
    }
    if (engine::IEventEngine::Current())
        engine::IEventEngine::Current()->InputBlocked() = 1; /* quit flag */
    if (::game::CSystemEventHandler::Current()) {
        CppDeleteObject(::game::CSystemEventHandler::Current(), 1);
        ::game::CSystemEventHandler::Current() = NULL;
    }
    if (game::net::CNetGame::Current()) {
        CppDeleteObject(game::net::CNetGame::Current(), 0);
        game::net::CNetGame::Current() = NULL;
    }
    if (::game::states::CGameState::Current()) {
        delete ::game::states::CGameState::Current(); /* virtual: scalar deleting destructor, slot 0 */
        ::game::states::CGameState::Current() = NULL;
    }
    if (engine::IGuiEngine::Current()) {
        IGuiEngine *gui = engine::IGuiEngine::Current();
        IGuiEngine_dtor(gui);
        game_delete(gui);
        engine::IGuiEngine::Current() = NULL;
    }
    if (engine::IGfxEngine::Current()) {
        IGfxEngine *gfx = engine::IGfxEngine::Current();
        IGfxEngine_dtor(gfx);
        game_delete(gfx);
        engine::IGfxEngine::Current() = NULL;
    }
    if (resources::CGfxManager::Current()) {
        CGfxManager *obj = resources::CGfxManager::Current();
        obj->~CGfxManager();
        game_delete(obj);
        resources::CGfxManager::Current() = NULL;
    }
    if (::game::CGameStateHandler::StateModule()) {
        FreeLibrary(::game::CGameStateHandler::StateModule());
        ::game::CGameStateHandler::StateModule()   = NULL;
        ::game::CGameStateHandler::StateModuleAux() = 0;
    }
    if (resources::CSoundManager::Current()) {
        CSoundManager *obj = resources::CSoundManager::Current();
        obj->~CSoundManager();
        game_delete(obj);
        resources::CSoundManager::Current() = NULL;
    }
    if (resources::CTextManager::Current()) {
        CppDeleteObject(resources::CTextManager::Current(), 0);
        resources::CTextManager::Current() = NULL;
    }

    /* the object registry: its vector is sorted (RegistryHolder::ShutdownVector, 0x59B4C0) before the registry is released at exit */
    RegistryHolder *registry = (RegistryHolder *)S4R_RegistryHolder_Get();
    RegistryHolder::ShutdownVector(registry->vec);

    if (::addons::SStartScreens::GuiSet()) {
        game_delete(::addons::SStartScreens::GuiSet());
        ::addons::SStartScreens::GuiSet() = NULL;
    }
    S4R_FreeSaveList();
    S4R_UnloadWinsock();
    timeEndPeriod(1);
}

/* 0x583250 - shutdown, destroy the event engine and the main window */
void CC_CDECL CGameStateHandler::Cleanup()
{
    CGameStateHandler::Shutdown();
    if (engine::IEventEngine::Current()) {
        CppDeleteObject(engine::IEventEngine::Current(), 0);
        engine::IEventEngine::Current() = NULL;
    }
    DestroyWindow(util::SAppGlobals::MainWindow());
}

#define EVN_MOUSE_POSITION 0x15

/* The original calls Tick again at once, so a menu keeps one processor core busy although its states only redraw every
 * 30 ms (videos and credits by their own clocks). The running game paces itself in CStateGame::Run. */
void CGameStateHandler::WaitWhileInMenus()
{
    constexpr DWORD kMenuWaitMilliseconds = 5; /* timeBeginPeriod(1) is set by Init */
    if (::game::states::game::CStateGame::Current() == NULL)
        MsgWaitForMultipleObjectsEx(0, NULL, kMenuWaitMilliseconds, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
}

/*
 * 0x4eab90 - one iteration of the main loop.
 *  - every 100 ms: send the cursor position to the event engine
 *  - when the state list changed: destroy the current state and create the next
 *    one from the front of the list (its factory gets the state's parameter)
 *  - dispatch window messages, update the sound engine, run the current state
 * Returns false to end the program.
 */
bool CC_CDECL CGameStateHandler::Tick()
{
    if (::game::CGameStateHandler::ScreenshotRequested())
        S4R_SaveScreenshot();

    if (::game::CGameStateHandler::LastMouseTick() == 0) {
        ::game::CGameStateHandler::LastMouseTick() = timeGetTime();
    } else {
        DWORD now = timeGetTime();
        if (now - ::game::CGameStateHandler::LastMouseTick() >= 100) {
            POINT pt;
            GetCursorPos(&pt);
            ScreenToClient(util::SAppGlobals::MainWindow(), &pt);

            CEvn_Event ev(EVN_MOUSE_POSITION, 0, (pt.y << 16) + pt.x);
            engine::IEventEngine::Current()->SendAMessage(ev);

            /* keep a steady 100 ms rhythm unless more than 10 ms behind */
            if (now - ::game::CGameStateHandler::LastMouseTick() - 100 < 10)
                ::game::CGameStateHandler::LastMouseTick() += 100;
            else
                ::game::CGameStateHandler::LastMouseTick() = now - 10;
        }
    }

    if (::game::CGameStateHandler::StateListChanged()) {
        ::game::CGameStateHandler::StateListChanged() = 0;
        engine::IEventEngine::Current()->InputBlocked() = 1; /* block input while switching */
        if (::game::states::CGameState::Current()) {
            delete ::game::states::CGameState::Current();
            ::game::states::CGameState::Current() = NULL;
        }
        if (::game::StateList::Count() == 0)
            return false;

        StateNode *node = ::game::StateList::Head()->next;
        ::game::states::CGameState::Current() = node->value.factory(node->value.param);
        node->prev->next = node->next;
        node->next->prev = node->prev;
        game_delete(node);
        ::game::StateList::Count()--;
        if (!::game::states::CGameState::Current())
            return false;
        engine::IEventEngine::Current()->InputBlocked() = 0;
    }

    if (!engine::IEventEngine::Current()->DispatchSystemMessages())
        return false;
    if (::game::CGameStateHandler::QuitRequested())
        return false;
    if (engine::ISoundEngine::Current())
        ISoundEngine_Perform(engine::ISoundEngine::Current());
    if (!::game::states::CGameState::Current())
        return true;
    if (engine::IGfxEngine::Current() && engine::IGuiEngine::Current() && engine::IGfxEngine::Current()->IsGfxEngineRebuilded())
        engine::IGuiEngine::Current()->Resize(-1, -1, -1, -1);
    return ::game::states::CGameState::Current()->Run();
}
