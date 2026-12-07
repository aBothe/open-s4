/* game/script/ScriptHelpers.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_SCRIPTHELPERS_HPP
#define S4R_SCRIPTHELPERS_HPP

#include "msvc6.h"
#include "game/script/CGameScriptManager.hpp"

/* small functions of the script code, used by CScriptManager (they call the linked Lua API, which stays original).
 * Each takes the Lua holder in ECX, as the original member-like functions do. */
namespace game::script {
/* 0x47f3c0: registers fn as the global function name (lua_pushcclosure, lua_setglobal) */
void CC_THISCALL S4R_RegisterCFunction(SLuaHolder *holder, void *fn, const char *name);
/* 0x47f800: true if the Lua values a and b (TObject pointers of the stack) are equal */
bool CC_THISCALL S4R_LuaEqualValues(SLuaHolder *holder, int a, int b);
/* 0x47f840: the argument `index` of the current C function is checked (lua_argerror on failure) */
void CC_THISCALL S4R_LuaCheckArg(SLuaHolder *holder, int index);
/* 0x47f460: registers every {name, function} entry of a table (the list ends with a null function); the executable has no
   references to it, so it is dead code of the original */
struct SScriptRegEntry {
    const char *name;
    void       *fn;
};
void CC_THISCALL S4R_RegisterFunctionTable(SLuaHolder *holder, const SScriptRegEntry *table);
}

#endif