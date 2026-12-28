/* game/script/ScriptLuaSearchCommands.hpp - Lua commands that search the building lists and the cell maps (ScriptLuaSearchCommands.cpp,
 * namespace game::script). All are cdecl Lua C functions without arguments (the arguments come from the Lua stack); each pushes
 * one number and returns the eax the original leaves after lua_pushnumber (the Lua state pointer). */
#ifndef S4R_GAME_SCRIPT_SCRIPTLUASEARCHCOMMANDS_HPP
#define S4R_GAME_SCRIPT_SCRIPTLUASEARCHCOMMANDS_HPP

#include "msvc6.h"

namespace game::script {

/* 0x483070 (cdecl; ret 0): six arguments (player, kind, x, y, radius, mode; the mode is optional and 1 when absent). Pushes 1 when
   an object of CBuildingLists::FirstObject(player, kind) lies within HexDistance <= radius of (x, y) and passes the mode test
   (mode 2 passes all; otherwise bit 25 of the object's word +0x14 must equal (mode == 1)), else 0 */
int CC_CDECL S4R_LuaCommand_483070(void);
/* 0x483280 (cdecl; ret 0): four arguments (player, kind, x, y). The record of kind + 83 * race (BuildingFootprint::At) gives the
   radius (the dword at +0x1EC); pushes 1 when an object of FirstObject(player, kind) lies strictly closer than that radius to
   (x, y) (the object's position is the dword at +0x50), else 0 */
int CC_CDECL S4R_LuaCommand_483280(void);
/* 0x483A10 (cdecl; ret 0): six arguments (player, x, y, otherPlayer, otherX, otherY). Both players 1..8 need a team and the same one; the cells
   (x, y) and (otherX, otherY) must lie on the map; the spiral of the word at 0x66E5FA is walked for an offset of the first cell whose
   owner (low nibble of its record) is player, and for an offset of the second cell whose owner is otherPlayer; the path search
   (AStarTiling::FindPath with flags player | 0x700) between the two cells gives 1 when it finds a route. Pushes 1 then, else 0. */
int CC_CDECL S4R_LuaCommand_483A10(void);

} /* namespace game::script */

#endif
