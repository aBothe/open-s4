/* game/script/ScriptMiscNatives.hpp - two Lua C functions of the script code (ScriptMiscNatives.cpp): cdecl, plain ret. */
#ifndef S4R_GAME_SCRIPT_SCRIPTMISCNATIVES_HPP
#define S4R_GAME_SCRIPT_SCRIPTMISCNATIVES_HPP

#include "msvc6.h"

namespace game::script {

/* 0x481740 (cdecl, plain ret; Lua name "Freeze", no arguments): two nested counting loops of 1000000000 steps each; the original
   keeps the counters in the stack frame, the rebuild keeps them volatile so the loops are not removed */
void CC_CDECL S4R_LuaFreeze(void);

/* 0x4817A0 (cdecl, plain ret; Lua name "db", three arguments x, y, player): the manakopter hall site search (0x425D50 of the
   building lists) runs when x and y are inside the map and the player is 0 or a player 1 to 8 whose team is above 0 */
void CC_CDECL S4R_LuaDb(void);

}

#endif
