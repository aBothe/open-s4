/* game/script/ScriptPlayerNatives.hpp - Lua C functions of the script code about the players (ScriptPlayerNatives.cpp):
   cdecl, plain ret; each reads its Lua argument itself (holder select and LuaCheckArg, as the other natives do). */
#ifndef S4R_GAME_SCRIPT_SCRIPTPLAYERNATIVES_HPP
#define S4R_GAME_SCRIPT_SCRIPTPLAYERNATIVES_HPP

#include "msvc6.h"

namespace game::script {

/* the script command "pfs" (0x482290, cdecl, plain ret, one Lua argument, a number): the argument is checked and read; nothing
   observable follows (see the .cpp) */
void CC_CDECL S4R_LuaPfs(void);

/* the script command "ActivateAI" (0x482300, cdecl, plain ret, one Lua argument, a number): for 1 to 8 the AI manager
   (CAIMain::Current) gets its PlayerAdded (vtable slot 7, 0x1C) */
void CC_CDECL S4R_LuaActivateAI(void);

}

#endif
