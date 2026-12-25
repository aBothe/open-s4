/* game/script/ScriptDebugOlNatives.hpp - the Lua script command registered under the name "ol" (its library is not identified; the
   name is from the registration table at 0x4819F0). Cdecl, plain ret, no Lua result. */
#ifndef S4R_GAME_SCRIPT_SCRIPTDEBUGOLNATIVES_HPP
#define S4R_GAME_SCRIPT_SCRIPTDEBUGOLNATIVES_HPP

namespace game::script {

/* 0x4819F0 (cdecl, plain ret; Lua name "ol"; two arguments: player, mode). The player 0 means 1. Mode 0 first walks every object
   of the object table (ids 1 to LastId): a building (kind 8) with state nibble 0xC whose owner is not the player gets its virtual
   slot 8 with 10000. Then, when the player is 1 to 8 with a team and the map is larger than 4 cells in each direction, the cells
   x and y from 2 up to the size minus 2 are visited: mode 0 or 1 calls the global object at 0x5F916C (slot 7) with (x, y, player)
   for each cell, mode 0 first handling the flagged cells (0x681CF0, bit 8) by the owner of the cell's entry (0x9040F8); a mode above
   1 calls the same slot only for cells whose entry has the low nibble 0. */
void CC_CDECL S4R_LuaOl(void);

}

#endif
