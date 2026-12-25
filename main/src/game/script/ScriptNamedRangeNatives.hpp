/* game/script/ScriptNamedRangeNatives.hpp - Lua C function of the script code that stores three clamped arguments into the range
   tables of the players (ScriptNamedRangeNatives.cpp): cdecl, plain ret, no results. Lua name not known (guess). */
#ifndef S4R_GAME_SCRIPT_SCRIPTNAMEDRANGENATIVES_HPP
#define S4R_GAME_SCRIPT_SCRIPTNAMEDRANGENATIVES_HPP

#include "msvc6.h"

namespace game::script {

/* 0x50F800 (cdecl, plain ret, no results). Argument 1 is the player (0 means all players 1 to 8; otherwise 1 to 8 with a team
   above 0). Argument 2 is a name that must match the name of one of the 23 range entries (0x5F6D48). Arguments 3, 4 and 5 are
   optional integers (-1 when not a number; a negative value is -2 after truncation). Each one is clamped to the entry's
   [min, max]; argument 5 defaults to argument 3 and argument 4 to argument 5 when they are -1. When all three are not negative,
   they are stored in the tables 0x805FB0 (argument 3), 0x80600C (argument 5) and 0x806068 (argument 4), at the row of the player
   (rows 1 to 8, 95 words each) and the column of the entry. */
void CC_CDECL S4R_LuaSetNamedRangeRow(void);

}

#endif
