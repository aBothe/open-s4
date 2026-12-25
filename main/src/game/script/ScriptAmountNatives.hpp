/* game/script/ScriptAmountNatives.hpp - the Lua C function "Amount" of the script code (ScriptAmountNatives.cpp):
   cdecl, plain ret; it reads its Lua arguments itself and pushes one number. */
#ifndef S4R_GAME_SCRIPT_SCRIPTAMOUNTNATIVES_HPP
#define S4R_GAME_SCRIPT_SCRIPTAMOUNTNATIVES_HPP

#include "msvc6.h"

namespace game::script {

/* 0x480BB0 (cdecl, plain ret; Lua name "Amount"; arguments player, type, sub): pushes the number of the word tables at 0x731EF8,
   0x731F14 and 0x731F18 for the player (1 to 8 with a team above 0) and the type (1 to 5); sub is clamped to 0 unless it is 0 to 2 */
void CC_CDECL S4R_LuaAmount(void);

}

#endif
