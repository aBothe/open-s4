/* game/CGameStateHandler.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CGAMESTATEHANDLER_HPP
#define S4R_CGAMESTATEHANDLER_HPP

#include "msvc6.h"
#include "msvc6_list.h"
#include "game/states/CGameState.hpp"

/* Game state machine (CGameStateHandler): std::list<GameState> of states still to come (the list object is StateList, see
   game/StateList.hpp; its node is the msvc6 node of the element GameState) */
typedef game::states::CGameState *(CC_CDECL *GameStateFactory)(int param);
struct GameState { GameStateFactory factory; int param; };
typedef msvc6::ListNode<GameState> StateNode; /* next, prev, value at +8 (0x10 bytes) */

static_assert(sizeof(StateNode) == 0x10, "StateNode");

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
