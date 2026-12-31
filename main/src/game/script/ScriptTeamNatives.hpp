/* game/script/ScriptTeamNatives.hpp - a Lua C function of the script code about the teams (ScriptTeamNatives.cpp): cdecl, plain ret. */
#pragma once

#include "msvc6.h"

namespace game::script {

/* 0x486680 (cdecl, plain ret, two Lua arguments): both numbers are read and checked; the team table lookup of the first one leaves
   nothing observable (see the .cpp); the Lua number 0 is pushed */
void CC_CDECL S4R_LuaTeamCheckPushZero(void);

}
