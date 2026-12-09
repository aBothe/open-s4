/*
 * ScriptLibraries.cpp - the command libraries of the game's Lua scripts: the Lua tables Buildings, Settlers, Vehicles,
 * Dialog ... that the scripts call (their functions are the rebuilt commands; their constants are the game's numbers).
 * Helpers: 0x47f3f0 (a library function), 0x47f4d0 (a library number), 0x47f490 (a table of library functions),
 * 0x47f540 (a table of library numbers), 0x47f580 (a constant table with a name prefix). The walkers 0x4875f0 (the
 * constants and the numbers) and 0x487750 (the function tables) call them. The Lua core (lua_*) stays original.
 */
#include "s4.h"
#include "game/script/ScriptHelpers.hpp"

#define g_luaState          GAME_VAR(void *, 0x00A340E4)                                      /* the current Lua state */
#define lua_beginblock      ((void (CC_CDECL *)(void))0x005A4460)
#define lua_endblock        ((void (CC_CDECL *)(void))0x005A44C0)
#define lua_getglobal       ((int (CC_CDECL *)(const char *))0x005A3870)                  /* the value of a global, as a stack index */
#define lua_isnil           ((int (CC_CDECL *)(int))0x005A3920)                           /* 1 for nil */
#define lua_newtable        ((int (CC_CDECL *)(void))0x005A3840)
#define lua_pushvalue       ((void (CC_CDECL *)(int))0x005A3E10)
#define lua_setglobal       ((void (CC_CDECL *)(const char *))0x005A38B0)
#define lua_pushstring      ((void (CC_CDECL *)(const char *))0x005A3CA0)
#define lua_pushcclosure    ((void (CC_CDECL *)(void *, int))0x005A3CD0)
#define lua_pushnumber      ((void (CC_CDECL *)(double))0x005A3C00)
#define lua_settable        ((void (CC_CDECL *)(void))0x005A37F0)                         /* table, key and value on the stack */

namespace game::script {

/* 0x47f3f0 (thiscall, three arguments: the library, the name, the function; ret 0xc): library[name] = fn, the library
   table is made (as a global) when it does not exist yet */
void CC_THISCALL S4R_LuaSetLibraryFunction(SLuaHolder *holder, const char *lib, const char *name, void *fn)
{
    g_luaState = holder->L;
    lua_beginblock();
    int table = lua_getglobal(lib);
    if (lua_isnil(table)) {
        table = lua_newtable();
        lua_pushvalue(table);
        lua_setglobal(lib);
    }
    lua_pushvalue(table);
    lua_pushstring(name);
    lua_pushcclosure(fn, 0);
    lua_settable();
    lua_endblock();
}

/* 0x47f4d0 (thiscall, the library, the name, a double; ret 0x10): library[name] = value */
void CC_THISCALL S4R_LuaSetLibraryNumber(SLuaHolder *holder, const char *lib, const char *name, double value)
{
    g_luaState = holder->L;
    lua_beginblock();
    int table = lua_getglobal(lib);
    if (lua_isnil(table)) {
        table = lua_newtable();
        lua_pushvalue(table);
        lua_setglobal(lib);
    }
    lua_pushvalue(table);
    lua_pushstring(name);
    lua_pushnumber(value);
    lua_settable();
    lua_endblock();
}

/* a function entry of a library table: the function first, then its name (0x47f490 reads it this way) */
struct LuaLibraryFunction {
    void       *fn;
    const char *name;
};
static_assert(sizeof(LuaLibraryFunction) == 8, "LuaLibraryFunction");

/* 0x47f490 (thiscall, the library and the table; ret 8): the entries from the first up to the one whose name is the next
   entry's name is 0 are registered; the first entry needs both fn and name, the others only a name (kept as in the original) */
void CC_THISCALL S4R_LuaRegisterFunctionLibrary(SLuaHolder *holder, const char *lib, const LuaLibraryFunction *table)
{
    if (!table->fn || !table->name)
        return;
    S4R_LuaSetLibraryFunction(holder, lib, table->name, table->fn);
    for (const LuaLibraryFunction *e = table + 1; e->name; e++)
        S4R_LuaSetLibraryFunction(holder, lib, e->name, e->fn);
}

/* a number entry of a library table: the name, then the value as a double at +8 (0x47f540 pushes its two dwords) */
struct LuaLibraryNumber {
    const char *name;
    uint32_t    pad4;
    double      value;
};
static_assert(sizeof(LuaLibraryNumber) == 0x10, "LuaLibraryNumber");

/* 0x47f540 (thiscall, the library and the table; ret 8): library[name] = value for every entry until a null name */
void CC_THISCALL S4R_LuaSetLibraryNumbers(SLuaHolder *holder, const char *lib, const LuaLibraryNumber *table)
{
    if (!table->name)
        return;
    for (const LuaLibraryNumber *e = table; e->name; e++)
        S4R_LuaSetLibraryNumber(holder, lib, e->name, e->value);
}

/* a constant of a constant table: the value (an int), then the name (0x47f580 reads it this way) */
struct LuaConstant {
    int         value;
    const char *name;
};
static_assert(sizeof(LuaConstant) == 8, "LuaConstant");

/* 0x47f580 (thiscall, the library, the name prefix, the table, the count; ret 0x10): every constant whose name is longer
   than the prefix becomes library[name without the prefix] = value; shorter names are left out (as in the original) */
void CC_THISCALL S4R_LuaRegisterConstants(SLuaHolder *holder, const char *lib, const char *prefix,
                                          const LuaConstant *table, unsigned count)
{
    unsigned prefixLen = prefix ? (unsigned)strlen(prefix) : 0;
    for (unsigned i = 0; i < count; i++) {
        const LuaConstant *c = &table[i];
        unsigned           len = (unsigned)strlen(c->name);
        if (len > prefixLen)
            S4R_LuaSetLibraryNumber(holder, lib, c->name + prefixLen, (double)c->value);
    }
}

}

namespace game::script {

/* the constant tables (0x4875f0, cdecl, the holder as the argument): the buildings, effects, goods, settlers, sounds and
   vehicles, then one number and the number tables of the library names */
void CC_CDECL S4R_LuaConstantLibraries(SLuaHolder *holder)
{
    S4R_LuaRegisterConstants(holder, "Buildings", "BUILDING_", (const LuaConstant *)0x005D41B8, 0x17B);
    S4R_LuaRegisterConstants(holder, "Effects", "EFFECT_", (const LuaConstant *)0x005D4D90, 0x56);
    S4R_LuaRegisterConstants(holder, "Goods", "GOOD_", (const LuaConstant *)0x005D5040, 0x2B);
    S4R_LuaRegisterConstants(holder, "Settlers", "SETTLER_", (const LuaConstant *)0x005D5198, 0x1B2);
    S4R_LuaRegisterConstants(holder, "Sounds", "SOUND_", (const LuaConstant *)0x005D5F28, 0x6D);
    S4R_LuaRegisterConstants(holder, "Vehicles", "VEHICLE_", (const LuaConstant *)0x005D6290, 0x3B);
    S4R_LuaSetLibraryNumber(holder, "Vehicles", "FOUNDATION_CART", 1048.0);   /* the double 0x4090180000000000 */
    S4R_LuaSetLibraryNumbers(holder, "Buildings", (const LuaLibraryNumber *)0x0062F708);
    S4R_LuaSetLibraryNumbers(holder, "Game", (const LuaLibraryNumber *)0x0062F9C0);
    S4R_LuaSetLibraryNumbers(holder, "Goods", (const LuaLibraryNumber *)0x0062FB18);
    S4R_LuaSetLibraryNumbers(holder, "Control", (const LuaLibraryNumber *)0x0062CC48);
    S4R_LuaSetLibraryNumbers(holder, "Dialog", (const LuaLibraryNumber *)0x0062F248);
    S4R_LuaSetLibraryNumbers(holder, "Menu", (const LuaLibraryNumber *)0x0062FB90);
    S4R_LuaSetLibraryNumbers(holder, "Magic", (const LuaLibraryNumber *)0x0062FD00);
    S4R_LuaSetLibraryNumbers(holder, "Events", (const LuaLibraryNumber *)0x0062FE08);
    S4R_LuaSetLibraryNumbers(holder, "Settlers", (const LuaLibraryNumber *)0x0062FF78);
    S4R_LuaSetLibraryNumbers(holder, "Vehicles", (const LuaLibraryNumber *)0x006300C0);
}

/* the function tables (0x487750, cdecl, the holder as the argument): the commands of the libraries */
void CC_CDECL S4R_LuaFunctionLibraries(SLuaHolder *holder)
{
    S4R_LuaRegisterFunctionLibrary(holder, "Buildings", (const LuaLibraryFunction *)0x0062F748);
    S4R_LuaRegisterFunctionLibrary(holder, "dbg", (const LuaLibraryFunction *)0x0062F7C0);
    S4R_LuaRegisterFunctionLibrary(holder, "Debug", (const LuaLibraryFunction *)0x0062F920);
    S4R_LuaRegisterFunctionLibrary(holder, "Effects", (const LuaLibraryFunction *)0x0062F9B0);
    S4R_LuaRegisterFunctionLibrary(holder, "Game", (const LuaLibraryFunction *)0x0062FA20);
    S4R_LuaRegisterFunctionLibrary(holder, "Goods", (const LuaLibraryFunction *)0x0062FB68);
    S4R_LuaRegisterFunctionLibrary(holder, "Magic", (const LuaLibraryFunction *)0x0062FD90);
    S4R_LuaRegisterFunctionLibrary(holder, "Map", (const LuaLibraryFunction *)0x0062FDC0);
    S4R_LuaRegisterFunctionLibrary(holder, "Sounds", (const LuaLibraryFunction *)0x0062FF68);
    S4R_LuaRegisterFunctionLibrary(holder, "Statistic", (const LuaLibraryFunction *)0x0062FFF0);
    S4R_LuaRegisterFunctionLibrary(holder, "Tutorial", (const LuaLibraryFunction *)0x00630038);
    S4R_LuaRegisterFunctionLibrary(holder, "Vehicles", (const LuaLibraryFunction *)0x00630100);
    S4R_LuaRegisterFunctionLibrary(holder, "Settlers", (const LuaLibraryFunction *)0x0062FF98);
    S4R_LuaRegisterFunctionLibrary(holder, "DarkTribe", (const LuaLibraryFunction *)0x00630150);
}

}
