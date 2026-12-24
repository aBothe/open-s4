/* game/script/ScriptScreenNatives.hpp - the Lua C function SetScreenPos (ScriptScreenNatives.cpp): cdecl, plain ret, two arguments.
   Namespace game::script. */
#ifndef S4R_GAME_SCRIPT_SCRIPTSCREENNATIVES_HPP
#define S4R_GAME_SCRIPT_SCRIPTSCREENNATIVES_HPP

#include "msvc6.h"

namespace game::script {

/* 0x486060 (cdecl, plain ret, two Lua arguments; Lua name "SetScreenPos"): sends event 0x13 (wParam = argument 2, lParam =
   argument 1) when the event engine exists */
void CC_CDECL S4R_LuaSetScreenPos(void);

}

#endif
