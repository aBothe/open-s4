/* game/CGameStateHandler.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CGAMESTATEHANDLER_HPP
#define S4R_CGAMESTATEHANDLER_HPP

#include "msvc6.h"
#include "msvc6_list.h"
#include "game/states/CGameState.hpp"
#include "game/GameState.hpp"

/* CGameStateHandler.cpp: CGameStateHandler (static members; the original keeps its data in globals) */
namespace game {
struct Resolution;      /* { width, height }, defined in CGameStateHandler_Render.cpp */
class CGameStateHandler {
public:
    /* the game's resolution table (0x665B40), 8 bytes per mode; 1 = 800x600, the menus */
    static const Resolution *Resolutions() { return reinterpret_cast<const Resolution *>(0x00665B40); }
    /* GfxEngine reported hardware objects as not usable / hardware rendering as not usable at all */
    static int &ObjectHardwareUnavailable() { return GAME_VAR(int, 0x007B8E70); }
    static int &LandscapeHardwareUnavailable() { return GAME_VAR(int, 0x007B8E6C); }
    static bool CC_CDECL Init();                                         /* 0x4eadf0 */
    static void CC_CDECL Shutdown();                                     /* 0x4eb4c0 */
    static void CC_CDECL Cleanup();                                      /* 0x583250 */
    static bool CC_CDECL Tick();                                         /* 0x4eab90 */
    static bool CC_CDECL PrepareDirectGameStart();                       /* 0x4eb620 */
    static void PushState(GameStateFactory factory, int param);          /* g_stateList.insert(end(), {factory, param}) */
    static void PushStateInlined(GameStateFactory factory, int param);   /* the same, as the compiler inlined it */
    /* the state handler's globals (0x7B93C8.. and the flags of the main loop) */
    static char &StateListChanged() { return GAME_VAR(char, 0x007B93DC); }
    static char &QuitRequested() { return GAME_VAR(char, 0x007B93DD); }
    static DWORD &LastMouseTick() { return GAME_VAR(DWORD, 0x007B93D8); }
    static char &ScreenshotRequested() { return GAME_VAR(char, 0x007B93E4); }
    static HMODULE &StateModule() { return GAME_VAR(HMODULE, 0x007B93E0); } /* RTComp.dll, FreeLibrary at shutdown */
    static int &StateModuleAux() { return GAME_VAR(int, 0x007B93E8); } /* the instance of RTComp.dll */
    static int &PossibleResolutions() { return GAME_VAR(int, 0x007B8E74); } /* resolution modes the GfxEngine accepts (1..3) */
};
}

#endif
