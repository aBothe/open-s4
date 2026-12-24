/* game/script/ScriptTutorialNatives.hpp - Lua C functions of the script code about the tutorial (ScriptTutorialNatives.cpp):
   cdecl, plain ret; each reads its Lua arguments itself (holder select and LuaCheckArg before each read, as the other natives do). */
#ifndef S4R_GAME_SCRIPT_SCRIPTTUTORIALNATIVES_HPP
#define S4R_GAME_SCRIPT_SCRIPTTUTORIALNATIVES_HPP

#include "msvc6.h"

namespace game::script {

/* 0x486F80 (cdecl, plain ret, any number of Lua arguments): CTutorial's flag reset (0x4BC700), then each argument is read and its
   flag cleared when it is 1 to 0xB8A; the GUI is resized at the end */
void CC_CDECL S4R_LuaTutorialResetClear(void);

/* 0x487010 and 0x487090 (cdecl, plain ret, any number of Lua arguments): each argument is read and its flag cleared when it is 0 to
   0xB8A (0x487090 calls the ClearFlag copy at 0x4BC840, the same body); the GUI is resized at the end */
void CC_CDECL S4R_LuaTutorialClearFlags(void);

/* 0x487290 (cdecl, plain ret, two Lua arguments): when both numbers are below the map width (unsigned), CTutorial::SetHandle runs */
void CC_CDECL S4R_LuaTutorialSetHandleInMap(void);

}

#endif
