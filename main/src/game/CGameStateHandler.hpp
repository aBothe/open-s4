/* game/CGameStateHandler.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CGAMESTATEHANDLER_HPP
#define S4R_CGAMESTATEHANDLER_HPP

#include "msvc6.h"
#include "msvc6_list.h"
#include "game/states/CGameState.hpp"
#include "game/GameState.hpp"

/* CGameStateHandler.cpp: CGameStateHandler (static members; the original keeps its data in globals) */
namespace game {
class CGameStateHandler {
public:
    static bool CC_CDECL Init();                                         /* 0x4eadf0 */
    static void CC_CDECL Shutdown();                                     /* 0x4eb4c0 */
    static void CC_CDECL Cleanup();                                      /* 0x583250 */
    static bool CC_CDECL Tick();                                         /* 0x4eab90 */
    static void PushState(GameStateFactory factory, int param);          /* g_stateList.insert(end(), {factory, param}) */
    static void PushStateInlined(GameStateFactory factory, int param);   /* the same, as the compiler inlined it */
};
}

#endif
