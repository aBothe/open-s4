/* game/CGameStateHandler.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CGAMESTATEHANDLER_HPP
#define S4R_CGAMESTATEHANDLER_HPP

#include "engine/IGfxEngine.hpp"
#include "msvc6.h"
#include "msvc6_list.h"
#include "game/states/CGameState.hpp"
#include "game/GameState.hpp"

/* CGameStateHandler.cpp: CGameStateHandler (static members; the original keeps its data in globals) */
namespace game {
class CGameStateHandler {
public:
    /* GfxEngine reported hardware objects as not usable / hardware rendering as not usable at all */
    /* 0x7B9398: the render configuration the engine was created with */
    static engine::SGfxRenderConfiguration &RenderConfiguration() { static engine::SGfxRenderConfiguration value{}; return value; }
    static int &ObjectHardwareUnavailable() { static int value{}; return value; } /* 0x7B8E70 */
    static int &LandscapeHardwareUnavailable() { static int value{}; return value; } /* 0x7B8E6C */
    static bool CC_CDECL Init();                                         /* 0x4eadf0 */
    static void CC_CDECL Shutdown();                                     /* 0x4eb4c0 */
    static void CC_CDECL Cleanup();                                      /* 0x583250 */
    static bool CC_CDECL Tick();                                         /* 0x4eab90 */
    /* rebuild only: outside a game, sleeps until window input or a few milliseconds pass */
    static void WaitWhileInMenus();
    static bool CC_CDECL PrepareDirectGameStart();                       /* 0x4eb620 */
    static void PushState(GameStateFactory factory, int param);          /* g_stateList.insert(end(), {factory, param}) */
    static void PushStateInlined(GameStateFactory factory, int param);   /* the same, as the compiler inlined it */
    /* the state handler's globals (0x7B93C8.. and the flags of the main loop) */
    static char &StateListChanged() { static char value{}; return value; } /* 0x7B93DC */
    static char &QuitRequested() { static char value{}; return value; } /* 0x7B93DD */
    static DWORD &LastMouseTick() { static DWORD value{}; return value; } /* 0x7B93D8 */
    static char &ScreenshotRequested() { static char value{}; return value; } /* 0x7B93E4 */
    static HMODULE &StateModule() { static HMODULE value{}; return value; } /* 0x7B93E0: RTComp.dll, FreeLibrary at shutdown */
    static int &StateModuleAux() { static int value{}; return value; } /* 0x7B93E8: the instance of RTComp.dll */
    static int &PossibleResolutions() { static int value{}; return value; } /* 0x7B8E74: resolution modes the GfxEngine accepts (1..3) */
};
}

#endif
