/* game/script/ScriptSettlerAreaNatives.hpp - Lua C functions of the script code about the settlers in an area
   (ScriptSettlerAreaNatives.cpp): cdecl, plain ret; each reads its Lua arguments itself (holder select and LuaCheckArg before
   each read). */
#ifndef S4R_GAME_SCRIPT_SCRIPTSETTLERAREANATIVES_HPP
#define S4R_GAME_SCRIPT_SCRIPTSETTLERAREANATIVES_HPP

#include "msvc6.h"

namespace game::script {

/* 0x480210 (cdecl, plain ret; Lua name "SetHealthInArea", six arguments: player, type, x, y, kind, target). The walk over the
   cells around (x, y) (NeighbourWalk, the end from the word table 0x66E5BE at kind) takes the settlers of the object store
   that are of the player and the type (0x446 matches any type) and have bit 0x02000000 set; each health is moved to target.
   Pushes the number 0 when x, y or the player are outside their ranges; otherwise nothing. */
void CC_CDECL S4R_LuaSetHealthInArea(void);

/* 0x480480 (cdecl, plain ret; Lua name "AmountInArea", five arguments: player, type, x, y, kind): the walk of SetHealthInArea counts
   the settlers that match (player, type, bit 0x02000000); the count is pushed as a number, or 0 when x, y or the player are out
   of range */
void CC_CDECL S4R_LuaAmountInArea(void);

}

#endif
