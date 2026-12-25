/* game/script/ScriptSettlerKillNatives.hpp - Lua C functions of the script code that kill settlers in an area
   (ScriptSettlerKillNatives.cpp): cdecl, plain ret; each reads its Lua arguments itself (holder select and LuaCheckArg before
   each read). */
#ifndef S4R_GAME_SCRIPT_SCRIPTSETTLERKILLNATIVES_HPP
#define S4R_GAME_SCRIPT_SCRIPTSETTLERKILLNATIVES_HPP

#include "msvc6.h"

namespace game::script {

/* 0x47FDB0 (cdecl, plain ret; Lua name "KillSelectableSettlers", six arguments: player, type, x, y, kind, hideFlag). Player -1
   and type -1 match any; otherwise the player is 1 to 8 with a team above 0 and the type is 1 to 66. x and y must be inside the
   map and kind 1 to 74 (its word in the table 0x66E5BE is the walk's end). Each settler (kind 1) of the walk cells whose flags'
   low nibble is 2 to 7 is killed (CMapObjectMgr::Kill with attacker 0, the id of the cell's object) when it matches the type and
   the player; when hideFlag is 0 its bit 0x100 is cleared first. Pushes nothing. */
void CC_CDECL S4R_LuaKillSelectableSettlers(void);

}

#endif
