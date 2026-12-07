/* game/script/ScriptFileChecks.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_SCRIPTFILECHECKS_HPP
#define S4R_SCRIPTFILECHECKS_HPP

#include "msvc6.h"

/* the script functions that check the installation's files (CheckFile / CheckFiles): C functions that read the Lua
 * stack (cdecl, no arguments) and keep their result in the game's check flag */
namespace game::script {
/* 0x4e1720: LuaCheckFile(name [, flags]): the file must exist (the flags are added to the check's mask); the result
 * is ANDed into the check flag, an invalid parameter clears it and traces an error */
void CC_CDECL S4R_LuaCheckFile();
}

#endif