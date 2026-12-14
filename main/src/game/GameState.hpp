/* game/GameState.hpp - GameState */
#ifndef S4R_GAME_GAMESTATE_HPP
#define S4R_GAME_GAMESTATE_HPP

#include "msvc6.h"
#include "msvc6_list.h"
#include "game/states/CGameState.hpp"

/* Game state machine (CGameStateHandler): std::list<GameState> of states still to come (the list object is StateList, see
   game/StateList.hpp; its node is the msvc6 node of the element GameState) */
typedef game::states::CGameState *(CC_CDECL *GameStateFactory)(int param);
struct GameState { GameStateFactory factory; int param; };
typedef msvc6::ListNode<GameState> StateNode; /* next, prev, value at +8 (0x10 bytes) */
static_assert(sizeof(StateNode) == 0x10, "StateNode");

#endif
