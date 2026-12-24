/* game/script/ScriptHelpers.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_SCRIPTHELPERS_HPP
#define S4R_SCRIPTHELPERS_HPP

#include "msvc6.h"
#include "game/script/CGameScriptManager.hpp"
#include "game/script/SScriptRegEntry.hpp"
#include "game/script/ScriptLuaCommands.hpp"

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
void CC_THISCALL S4R_RegisterFunctionTable(SLuaHolder *holder, const SScriptRegEntry *table);

/* the command libraries (ScriptLibraries.cpp): the entry layouts are those of the original tables */
struct LuaLibraryFunction;
struct LuaLibraryNumber;
struct LuaConstant;
/* 0x47f3f0: library[name] = fn */
void CC_THISCALL S4R_LuaSetLibraryFunction(SLuaHolder *holder, const char *lib, void *fn, const char *name);
/* 0x47f4d0: library[name] = value */
void CC_THISCALL S4R_LuaSetLibraryNumber(SLuaHolder *holder, const char *lib, const char *name, double value);
/* 0x47f490: a table of {name, fn} entries as library functions */
void CC_THISCALL S4R_LuaRegisterFunctionLibrary(SLuaHolder *holder, const char *lib, const LuaLibraryFunction *table);
/* 0x47f540: a table of {name, _, value} entries as library numbers */
void CC_THISCALL S4R_LuaSetLibraryNumbers(SLuaHolder *holder, const char *lib, const LuaLibraryNumber *table);
/* 0x47f580: a table of {value, name} constants, the names without their prefix */
void CC_THISCALL S4R_LuaRegisterConstants(SLuaHolder *holder, const char *lib, const char *prefix,
                                          const LuaConstant *table, unsigned count);
/* 0x4875f0 and 0x487750 (cdecl, the holder as the argument): the constant tables and the function tables */
void CC_CDECL S4R_LuaConstantLibraries(SLuaHolder *holder);
void CC_CDECL S4R_LuaFunctionLibraries(SLuaHolder *holder);
/* test switch: reads the library entries back through the Lua API and logs the counts (S4REBUILD_LUACHECK) */
void CC_CDECL S4R_LuaCheckLibraries(SLuaHolder *holder);

/* the fighting strength commands (ScriptFightingStrength.cpp): cdecl Lua C functions; they read the player (and the value
   for the setter) from the Lua stack. 0x4840A0 and 0x484960. */
int  CC_CDECL S4R_LuaGetOffenceFightingStrength(void);
void CC_CDECL S4R_LuaSetFightingStrength(void);

/* the number getters of the scripts (ScriptGameGetters.cpp): cdecl Lua C functions without arguments; each pushes one number and
   returns the Lua state pointer in eax, as the original does. */
int CC_CDECL S4R_LuaGetDifficulty(void);            /* 0x484070 */
int CC_CDECL S4R_LuaLocalPlayer(void);              /* 0x4844A0 */
int CC_CDECL S4R_LuaNumberOfPlayers(void);          /* 0x4844D0 */
int CC_CDECL S4R_LuaWidth(void);                    /* 0x485F40 */
int CC_CDECL S4R_LuaHeight(void);                   /* 0x485F70 */
int CC_CDECL S4R_LuaGetCurrentZoomFactor(void);     /* 0x486BE0 */
int CC_CDECL S4R_LuaIsAlmostAllLandExplored(void);  /* 0x484130 */
int CC_CDECL S4R_LuaRandom100(void);                /* 0x4845C0 */

/* more Lua commands of ScriptGameGetters.cpp (the names of the commands are guesses where the original's are not known) */
void CC_CDECL S4R_LuaPlayGuiSound(void);            /* 0x4865E0 */
int  CC_CDECL S4R_LuaStrengthPercent(void);         /* 0x486720 */
int  CC_CDECL S4R_LuaStatValueB(void);              /* 0x4867E0 */
int  CC_CDECL S4R_LuaStatBlock78(void);             /* 0x486860 */
int  CC_CDECL S4R_LuaStatBlock7C(void);             /* 0x4868E0 */
int  CC_CDECL S4R_LuaStatValueC(void);              /* 0x486960 */
int  CC_CDECL S4R_LuaKind1ByAttackerTotal(void);    /* 0x486A20 */
void CC_CDECL S4R_LuaSetFogFlag(void);              /* 0x486AA0 */
void CC_CDECL S4R_LuaSelectControl(void);           /* 0x486EF0 */
void CC_CDECL S4R_LuaReleaseSettler(void);          /* 0x47FD60 (ScriptGameGetters.cpp) */
void CC_CDECL S4R_LuaPlayerKindCount(void);         /* 0x480010 (ScriptGameGetters.cpp) */
}

#endif