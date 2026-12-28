/* game/script/ScriptLuaCommandsMore.hpp - Lua commands of the script code (ScriptLuaCommandsMore.cpp, namespace game::script).
 * All are cdecl Lua C functions without arguments (the arguments come from the Lua stack). The getters push one number; the
 * others push nothing. Their eax at the ret is not reproduced (as for the other void commands of ScriptLuaCommands.cpp). */
#ifndef S4R_GAME_SCRIPT_SCRIPTLUACOMMANDSMORE_HPP
#define S4R_GAME_SCRIPT_SCRIPTLUACOMMANDSMORE_HPP

#include "msvc6.h"

namespace game::script {

/* 0x482BB0 (cdecl; ret 0): allocates 1000000000 bytes and frees them again when the allocation succeeds */
void CC_CDECL S4R_LuaCommand_482BB0(void);
/* 0x482BD0 (cdecl; ret 0): Debug.FatalError: BBSupportDbgReport with the script's file and line; an int3 when it answers 1 */
void CC_CDECL S4R_LuaCommand_482BD0(void);
/* 0x482BF0 (cdecl; ret 0): one argument (a string); shown on the message line (CTextMsgHandler::ShowText, force 1) */
void CC_CDECL S4R_LuaCommand_482BF0(void);
/* 0x482E00 (cdecl; ret 0): one argument (an object id above zero); the object, when it is a building (kind 8) without the
   flag 0x4000000 in its word at +0x14, is demolished (CBuilding::Demolish, 0x41FA60) */
void CC_CDECL S4R_LuaCommand_482E00(void);
/* 0x483440 (cdecl; ret 0): one argument (a building type); copies the selection (0x794C0C..0x794C10, u16 ids) and pushes 1
   when one of the selected buildings has that type, else 0. The block is freed through the end pointer, as the original does */
void CC_CDECL S4R_LuaCommand_483440(void);
/* 0x483620 (cdecl; ret 0): two arguments (player, kind); walks the object list from CBuildingLists::FirstObject and pushes a
   count: for each object, the sum of two bytes of its data when the type passes CBuilding::StateTest, else one when its
   data flag byte is zero */
void CC_CDECL S4R_LuaCommand_483620(void);
/* 0x483840 (cdecl; ret 0): two arguments (object id, action); for a building: action 0 calls its vtable slot 4, 1 demolishes it,
   2 calls RemoveFromMap with 0; other actions do nothing */
void CC_CDECL S4R_LuaCommand_483840(void);
/* 0x483D70 (cdecl; ret 0): four arguments (player, x, y, radius); pushes the byte that 0x51CF60 gives for them (0 when a test
   fails: the player has a team, x and y are below the map size, radius is 1..0x4A) */
void CC_CDECL S4R_LuaCommand_483D70(void);

} /* namespace game::script */

#endif
