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
/* 0x4e17d0: LuaCheckFiles(format, from, to [, flags]): CheckFileCore on the names format(i) for i = from..to */
void CC_CDECL S4R_LuaCheckFiles();
/* 0x4e13e0: CheckFileCore(name, flags): the file check that LuaCheckFile and CheckFiles use; the flags select the
   rules (0x10000 must not exist, 0x40000 may be missing, 0x20000 inside the library, 0x80000 not outside in production) */
}

/* 0x4e13e0: the file check core that LuaCheckFile and CheckFiles use (global, cdecl) */
bool CC_CDECL S4R_CheckFileCore(const char *name, int flags);

#endif