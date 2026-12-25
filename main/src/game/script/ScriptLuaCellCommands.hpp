/* game/script/ScriptLuaCellCommands.hpp - Lua commands of the script code that change map cells (ScriptLuaCellCommands.cpp,
 * namespace game::script). All are cdecl Lua 3.2 functions without arguments (the arguments come from the Lua stack) and
 * return nothing. */
#ifndef S4R_GAME_SCRIPT_SCRIPTLUACELLCOMMANDS_HPP
#define S4R_GAME_SCRIPT_SCRIPTLUACELLCOMMANDS_HPP

#include "msvc6.h"

namespace game::script {

/* 0x481E50 (cdecl): one string argument; a non-empty string goes to 0x47F900 (thiscall on the holder; not named yet) */
void CC_CDECL S4R_LuaCommand_481E50(void);
/* 0x481EE0 (cdecl): two arguments (x, y); when both are 2..size-3, the cell's kind byte picks slot 3 (kind above 8) or
   slot 4 of the tiling object (0x5F916C) with (x, y) */
void CC_CDECL S4R_LuaCommand_481EE0(void);
/* 0x481F80 (cdecl): four arguments (x, y, shape, kind); for each offset 0..count of the ring table at 0x66E5BE + 4 * shape
   (inclusive) the cell (x + dx, y + dy) inside the map gets CBuildingSiteRole::SetCellKindAndTile (0x401C90) with kind */
void CC_CDECL S4R_LuaCommand_481F80(void);
/* 0x4820A0 (cdecl): two arguments (x, y); the goal finder (0x64F0C0) gets slot 3 with (x, y, 0) */
void CC_CDECL S4R_LuaCommand_4820A0(void);
/* 0x482110 (cdecl): two arguments (x, y); the goal finder (0x64F0C0) gets slot 4 with (x, y, 1) */
void CC_CDECL S4R_LuaCommand_482110(void);
/* 0x482180 (cdecl): two arguments (x, y); as 0x481EE0 with slots 5 and 6 of the tiling object */
void CC_CDECL S4R_LuaCommand_482180(void);
/* 0x482220 (cdecl): two string arguments (name, value); CellProperty::SetRowTagByName (0x581AF0) with the name and the
   first byte of the value, when both strings are set */
void CC_CDECL S4R_LuaCommand_482220(void);
/* 0x482350 (cdecl): five arguments (x, y, shape, flag, wide); clears bit 7 of the flags of the cells of the ring tables
   and, for the cells with kind above 8, calls slot 7 of the tiling object (x, y, 1) when the owner nibble is 0, then sets
   bit 7 (see ScriptLuaCellCommands.cpp) */
void CC_CDECL S4R_LuaCommand_482350(void);
/* 0x4825E0 (cdecl): one argument (an object id 1..0xFFFF); for an object of kind 8 the cells of the spiral of radius N
   around its position get bit 7 of the flags, N taken from the record of its owner and type (0x68CFE8) */
void CC_CDECL S4R_LuaCommand_4825E0(void);

} /* namespace game::script */

#endif
