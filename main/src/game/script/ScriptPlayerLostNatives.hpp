/* game/script/ScriptPlayerLostNatives.hpp - three Lua C functions about the lost state of a player (ScriptPlayerLostNatives.cpp):
   cdecl, plain ret, one integer argument each. Namespace game::script. */
#ifndef S4R_GAME_SCRIPT_SCRIPTPLAYERLOSTNATIVES_HPP
#define S4R_GAME_SCRIPT_SCRIPTPLAYERLOSTNATIVES_HPP

#include "msvc6.h"

namespace game::script {

/* 0x484CD0 (cdecl, plain ret; Lua name "PlayerLost"): marks the player given as argument 1 as lost and sends event 0x38 for it */
void CC_CDECL S4R_LuaPlayerLost(void);

/* 0x484DC0 (cdecl, plain ret; Lua name "EnemyPlayersLost"): for every player whose team differs from the team of argument 1, marks
   it lost and sends event 0x38 for it */
void CC_CDECL S4R_LuaEnemyPlayersLost(void);

/* 0x484F90 (cdecl, plain ret; Lua name "DefaultPlayerLostCheck"): marks the player given as argument 1 as lost when it has no
   listed building (0x485090) */
void CC_CDECL S4R_LuaDefaultPlayerLostCheck(void);

}

#endif
