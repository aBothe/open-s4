/* game/script/ScriptSettlerNatives.hpp - Lua C functions of the script code about the settlers (ScriptSettlerNatives.cpp):
   cdecl, plain ret; each reads its Lua arguments itself (holder select and LuaCheckArg before each read). */
#ifndef S4R_GAME_SCRIPT_SCRIPTSETTLERNATIVES_HPP
#define S4R_GAME_SCRIPT_SCRIPTSETTLERNATIVES_HPP

#include "msvc6.h"

namespace game::script {

/* 0x47FAE0 (cdecl, plain ret; Lua name "AddSettlers", five arguments x, y, player, kind, count): when x and y are inside the map,
   the player is 1 to 8 with a team above 0, the kind is 1 to 66 and the count is 1 to 1000, CSettlers::PlaceOrder (0x455370) is
   called with x, y, player, kind, count and addCount 1; the number it returns is not read */
void CC_CDECL S4R_LuaAddSettlers(void);

}

#endif
