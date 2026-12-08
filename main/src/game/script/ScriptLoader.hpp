/* game/script/ScriptLoader.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_SCRIPTLOADER_HPP
#define S4R_SCRIPTLOADER_HPP

#include "msvc6.h"
#include "game/script/CGameScriptManager.hpp"
#include "game/script/IScriptFile.hpp"

/* the Lua state of the scripts and its loading: the holder is the object of SLuaHolder (the state in its first word) */
namespace game::script {
/* 0x47f060: opens a Lua state into the holder (given in ECX) and returns the holder */
SLuaHolder *CC_THISCALL S4R_LuaHolderCreate(SLuaHolder *holder);
/* 0x47f0a0: closes the holder's Lua state */
void CC_THISCALL S4R_LuaHolderDestroy(SLuaHolder *holder);
/* 0x47f0c0: runs the text of a script file object in the holder's state; true if it ran without an error */
bool CC_THISCALL S4R_RunScriptFile(SLuaHolder *holder, IScriptFile *file);
/* 0x47f120: reads the file name and runs its text in the holder's state; false if it cannot be read or run */
bool CC_THISCALL S4R_LoadScriptFile(SLuaHolder *holder, const char *name);
/* the whole file `name` as script text (*buf, game_new'd, freed with game_delete; *size); false when it cannot be read */
bool S4R_ReadScriptText(const char *name, char **buf, unsigned *size);
/* 0x47f600: the global `name` becomes the number (lo, hi as the two halves of a double); nothing if name is null */
void CC_THISCALL S4R_SetGlobalValue(SLuaHolder *holder, const char *name, unsigned lo, unsigned hi);
}

#endif