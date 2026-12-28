/* game/script/ScriptLuaCommands.hpp - Lua commands of the script code (ScriptLuaCommands.cpp, namespace game::script).
 * All are cdecl Lua C functions without arguments (the arguments come from the Lua stack). The getters return the eax the
 * original leaves after lua_pushnumber (the Lua state pointer); the setters return nothing. */
#ifndef S4R_GAME_SCRIPT_SCRIPTLUACOMMANDS_HPP
#define S4R_GAME_SCRIPT_SCRIPTLUACOMMANDS_HPP

#include "msvc6.h"

namespace game::script {

/* 0x482810 (cdecl; ret 0): three arguments; sends an event through the event sender (0xA32A28 +0x24, slot 4) when the
   first is 0..85 and the other two are below the map size (the sender's answer is not used) */
void CC_CDECL S4R_LuaCommand_482810(void);
/* 0x4828E0 (cdecl; ret 0): four arguments; two cell positions (x low word, y high word) to the sender's slot 6 when both
   coordinates of each pair are 1..size-2 */
void CC_CDECL S4R_LuaCommand_4828E0(void);
/* 0x4829E0 (cdecl; ret 0): four arguments; the sender's slot 8 with (kind, 0, x, y, parameter, 0), no test */
void CC_CDECL S4R_LuaCommand_4829E0(void);
/* 0x482AB0 (cdecl; ret 0): one argument; the player 1..8 goes to the AI object (0x65F01C) slot 8 */
void CC_CDECL S4R_LuaCommand_482AB0(void);
/* 0x482B00 (cdecl; ret 0): the same body as 0x482AB0 (the original has two copies) */
void CC_CDECL S4R_LuaCommand_482B00(void);
/* 0x482C50 (cdecl; ret 0): two arguments; IGfxEngine::ShowCachePage (stdcall import) of the engine at 0xA32A08, when it is set */
void CC_CDECL S4R_LuaCommand_482C50(void);
/* 0x482CE0 (cdecl; ret 0): four arguments; pushes the number 0x424940 gives for them (0 when a test fails) */
int CC_CDECL S4R_LuaCommand_482CE0(void);
/* 0x482E60 (cdecl; ret 0): as 0x482CE0 with -1 as the last argument of 0x424940 */
int CC_CDECL S4R_LuaCommand_482E60(void);
/* 0x482F80 (cdecl; ret 0): three arguments; pushes CBuildingLists::CountOf (0x4261D0) when the tests pass, else 0 */
int CC_CDECL S4R_LuaCommand_482F80(void);
/* 0x483560 (cdecl; ret 0): two arguments; walks the object list from CBuildingLists::FirstObject; pushes 0 or 1 */
int CC_CDECL S4R_LuaCommand_483560(void);
/* 0x483720 (cdecl; ret 0): two arguments; pushes CBuildingLists::FirstObject (0x426020) of them */
int CC_CDECL S4R_LuaCommand_483720(void);
/* 0x4837B0 (cdecl; ret 0): one argument (an object id); pushes the value of 0x43CD00 for a building of kind 0x20 or 0x21, else 0 */
int CC_CDECL S4R_LuaCommand_4837B0(void);
/* 0x483D30 (cdecl; ret 0): one argument; the object at 0x66063C gets slot 13 with (argument != 0) */
void CC_CDECL S4R_LuaCommand_483D30(void);
/* 0x4826D0 (cdecl; ret 0): five arguments; 0x4B6E50 with (player, spell, x, y, (flagBits | 8) << 24, 0) when the tests pass, then the
   AI object's slot 8 with player when player is 1..8 */
void CC_CDECL S4R_LuaCommand_4826D0(void);
/* 0x4838D0 (cdecl; ret 0): five arguments; the event sender's slot 4 with (effect, variant, x, y, parameter, 0, 0) when the tests pass */
void CC_CDECL S4R_LuaCommand_4838D0(void);
/* the counting commands (cdecl; ret 0): they push a number; see ScriptLuaCommands.cpp */
int CC_CDECL S4R_LuaCommand_4800C0(void);
int CC_CDECL S4R_LuaCommand_480750(void);
int CC_CDECL S4R_LuaCommand_480EB0(void);
int CC_CDECL S4R_LuaCommand_4814D0(void);
int CC_CDECL S4R_LuaCommand_483F00(void);
int CC_CDECL S4R_LuaCommand_485C00(void);

} /* namespace game::script */

#endif
