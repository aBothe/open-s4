/**
 * @file ScriptLibraries.cpp
 * @brief free functions of the script code (namespace game::script)
 * @details
 *   the command libraries the scripts see as Lua tables (Buildings, Settlers, Vehicles, Dialog, Game ...): the walkers 0x4875F0 (constant tables with a name prefix, the numbers of the libraries) and 0x487750 (function tables), with their helpers 0x47F3F0 (library function), 0x47F4D0 (library number), 0x47F490 (function table), 0x47F540 (number table), 0x47F580 (constant table). Checked: 977 hooks with 0 stack mismatches; Tutorial 12 (`S4REBUILD_MAP`) seed trace identical with the seven hooks left out. The table contents are read from the disassembly, not yet checked by a script that calls them.
 */

/*
 * ScriptLibraries.cpp - the command libraries of the game's Lua scripts: the Lua tables Buildings, Settlers, Vehicles,
 * Dialog ... that the scripts call (their functions are the rebuilt commands; their constants are the game's numbers).
 * Helpers: 0x47f3f0 (a library function), 0x47f4d0 (a library number), 0x47f490 (a table of library functions),
 * 0x47f540 (a table of library numbers), 0x47f580 (a constant table with a name prefix). The walkers 0x4875f0 (the
 * constants and the numbers) and 0x487750 (the function tables) call them. The Lua core (lua_*) stays original.
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "lua/LuaCore.hpp"
#include "game/script/ScriptHelpers.hpp"

#include "game/script/CGameScriptManager.hpp"
#include "game/script/SLuaHolder.hpp"

#define lua_beginblock      lua::BeginBlock
#define lua_endblock        lua::EndBlock
#define lua_getglobal       lua::GetGlobal                  /* the value of a global, as a stack index */
#define lua_isnil           lua::IsNil                           /* 1 for nil */
#define lua_newtable        lua::CreateTable
#define lua_pushvalue       lua::PushObject
#define lua_setglobal       lua::SetGlobal
#define lua_pushstring      lua::PushString
#define lua_pushcclosure    lua::PushCClosure
#define lua_pushnumber      lua::PushNumber
#define lua_settable        lua::SetTable                         /* table, key and value on the stack */

namespace game::script {

/* 0x47f3f0 (thiscall, three arguments: the library, the function, the name; ret 0xc): library[name] = fn, the library
   table is made (as a global) when it does not exist yet */
void CC_THISCALL S4R_LuaSetLibraryFunction(SLuaHolder *holder, const char *lib, void *fn, const char *name)
{
    holder->Select();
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
    holder->Select();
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

/* a function entry of a library table: the name first, then the function (0x47f490 reads it this way: the name at +0,
   the function at +4) */
struct LuaLibraryFunction {
    const char *name;
    void       *fn;
};
static_assert(sizeof(LuaLibraryFunction) == 8, "LuaLibraryFunction");

/* 0x47f490 (thiscall, the library and the table; ret 8): the entries from the first up to the one whose name is the next
   entry's name is 0 are registered; the first entry needs both fn and name, the others only a name (kept as in the original) */
void CC_THISCALL S4R_LuaRegisterFunctionLibrary(SLuaHolder *holder, const char *lib, const LuaLibraryFunction *table)
{
    if (!table->name || !table->fn)
        return;
    S4R_LuaSetLibraryFunction(holder, lib, table->fn, table->name);
    /* the walk stops at an entry whose name or function is null (the original's two tests per entry) */
    for (const LuaLibraryFunction *e = table + 1; e->name && e->fn; e++)
        S4R_LuaSetLibraryFunction(holder, lib, e->fn, e->name);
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

#define lua_rawgettable        lua::RawGetTable                          /* key on the stack, the value replaces it */
#define lua_tonumber        lua::GetNumber
#define lua_isfunction      lua::IsFunction

namespace game::script {

/* test switch (not part of the original): reads every library entry back through the Lua API and logs how many match
   (the constants and numbers: the value; the functions: a function value). Called when S4REBUILD_LUACHECK is set. */
static unsigned LuaReadNumber(const char *lib, const char *name, double *out)
{
    /* the sequence of the save code (CGameScriptManager_SaveLoad.cpp): the table, the key, the value */
    int table = lua_getglobal(lib);
    lua_pushvalue(table);   /* the registration's pattern: the table is a copy on top, the key above it */
    lua_pushstring(name);
    int value = lua_rawgettable();
    *out = lua_tonumber(value);
    (void)table;
    return 1;
}

void CC_CDECL S4R_LuaCheckLibraries(SLuaHolder *holder)
{
    holder->Select();
    static const char *const kLibs[] = {"Buildings", "Settlers", "Vehicles", "Dialog", "Game", "dbg"};
    bool allPresent = true;
    for (const char *lib : kLibs) {
        lua_beginblock();
        int value = lua_getglobal(lib);
        int isNil = lua_isnil(value);
        lua_endblock();
        S4R_Log("lua check: global %s is %s", lib, isNil ? "nil" : "a value");
        if (isNil)
            allPresent = false;
    }
    if (!allPresent) {
        S4R_Log("lua check: a library is missing, the entries are not read");
        return;
    }
    unsigned okNumbers = 0, badNumbers = 0, skipped = 0, shadowed = 0, okFunctions = 0, badFunctions = 0;
    struct Group { const char *lib; const char *prefix; const LuaConstant *table; unsigned count; };
    const Group groups[] = {
        {"Buildings", "BUILDING_", (const LuaConstant *)EXE_ADDRESS(0x005D41B8), 0x17B}, {"Effects", "EFFECT_", (const LuaConstant *)EXE_ADDRESS(0x005D4D90), 0x56},
        {"Goods", "GOOD_", (const LuaConstant *)EXE_ADDRESS(0x005D5040), 0x2B},          {"Settlers", "SETTLER_", (const LuaConstant *)EXE_ADDRESS(0x005D5198), 0x1B2},
        {"Sounds", "SOUND_", (const LuaConstant *)EXE_ADDRESS(0x005D5F28), 0x6D},        {"Vehicles", "VEHICLE_", (const LuaConstant *)EXE_ADDRESS(0x005D6290), 0x3B},
    };
    for (const Group &g : groups) {
        unsigned prefixLen = (unsigned)strlen(g.prefix);
        for (unsigned i = 0; i < g.count; i++) {
            const char *name = g.table[i].name;
            if (strlen(name) <= prefixLen) {
                skipped++;
                continue;
            }
            /* a later entry with the same key replaces this one (BUGS 260), so its value is the expected one */
            int expected = g.table[i].value;
            for (unsigned j = i + 1; j < g.count; j++) {
                const char *later = g.table[j].name;
                if (strlen(later) > prefixLen && strcmp(later + prefixLen, name + prefixLen) == 0)
                    expected = g.table[j].value;
            }
            if (expected != g.table[i].value)
                shadowed++;
            double got = 0;
            LuaReadNumber(g.lib, name + prefixLen, &got);
            if (got == (double)expected) okNumbers++; else { badNumbers++; if (badNumbers <= 8) S4R_Log("lua check bad: %s.%s got %d expected %d", g.lib, name + prefixLen, (int)got, expected); }
        }
    }
    struct NumberTable { const char *lib; const LuaLibraryNumber *table; };
    const NumberTable numberTables[] = {
        {"Buildings", (const LuaLibraryNumber *)EXE_ADDRESS(0x0062F708)}, {"Game", (const LuaLibraryNumber *)EXE_ADDRESS(0x0062F9C0)},
        {"Goods", (const LuaLibraryNumber *)EXE_ADDRESS(0x0062FB18)},     {"Control", (const LuaLibraryNumber *)EXE_ADDRESS(0x0062CC48)},
        {"Dialog", (const LuaLibraryNumber *)EXE_ADDRESS(0x0062F248)},    {"Menu", (const LuaLibraryNumber *)EXE_ADDRESS(0x0062FB90)},
        {"Magic", (const LuaLibraryNumber *)EXE_ADDRESS(0x0062FD00)},     {"Events", (const LuaLibraryNumber *)EXE_ADDRESS(0x0062FE08)},
        {"Settlers", (const LuaLibraryNumber *)EXE_ADDRESS(0x0062FF78)},  {"Vehicles", (const LuaLibraryNumber *)EXE_ADDRESS(0x006300C0)},
    };
    for (const NumberTable &t : numberTables)
        for (const LuaLibraryNumber *e = t.table; e->name; e++) {
            double got = 0;
            LuaReadNumber(t.lib, e->name, &got);
            if (got == e->value) okNumbers++; else { badNumbers++; if (badNumbers <= 8) S4R_Log("lua check bad: %s.%s got %d expected %d", t.lib, e->name, (int)got, (int)e->value); }
        }
    struct FunctionTable { const char *lib; const LuaLibraryFunction *table; };
    const FunctionTable functionTables[] = {
        {"Buildings", (const LuaLibraryFunction *)EXE_ADDRESS(0x0062F748)}, {"dbg", (const LuaLibraryFunction *)EXE_ADDRESS(0x0062F7C0)},
        {"Debug", (const LuaLibraryFunction *)EXE_ADDRESS(0x0062F920)},     {"Effects", (const LuaLibraryFunction *)EXE_ADDRESS(0x0062F9B0)},
        {"Game", (const LuaLibraryFunction *)EXE_ADDRESS(0x0062FA20)},      {"Goods", (const LuaLibraryFunction *)EXE_ADDRESS(0x0062FB68)},
        {"Magic", (const LuaLibraryFunction *)EXE_ADDRESS(0x0062FD90)},     {"Map", (const LuaLibraryFunction *)EXE_ADDRESS(0x0062FDC0)},
        {"Sounds", (const LuaLibraryFunction *)EXE_ADDRESS(0x0062FF68)},    {"Statistic", (const LuaLibraryFunction *)EXE_ADDRESS(0x0062FFF0)},
        {"Tutorial", (const LuaLibraryFunction *)EXE_ADDRESS(0x00630038)},  {"Vehicles", (const LuaLibraryFunction *)EXE_ADDRESS(0x00630100)},
        {"Settlers", (const LuaLibraryFunction *)EXE_ADDRESS(0x0062FF98)},  {"DarkTribe", (const LuaLibraryFunction *)EXE_ADDRESS(0x00630150)},
    };
    for (const FunctionTable &t : functionTables)
        for (const LuaLibraryFunction *e = t.table; e->name; e++) {
            lua_beginblock();
            int table = lua_getglobal(t.lib);
            lua_pushvalue(table);
            lua_pushstring(e->name);
            int value = lua_rawgettable();
            int isFn = lua_isfunction(value);
            lua_endblock();
            if (isFn) okFunctions++; else badFunctions++;
        }
    /* errors: each chunk must fail and come back here (the library leaves a failing chunk by longjmp), and the state
       must still run a chunk afterwards. The last failing one raises inside foreach, below a second C frame. */
    static const char *const kFailing[] = {
        "x = (", "local a = nil; a()", "error('lua check')", "foreach({1}, function(k, v) error('lua check') end)",
    };
    unsigned caught = 0;
    for (const char *chunk : kFailing)
        if (holder->DoString(chunk) == 0)
            caught++;
    int after = holder->DoString("foreach({1}, function(k, v) end)");
    S4R_Log("lua check: errors caught %u of 4, a chunk after them %s", caught, after ? "ran" : "failed");
    S4R_Log("lua check: constants and numbers ok %u bad %u (constants without a prefix skipped %u, replaced by a later one %u); functions ok %u bad %u",
            okNumbers, badNumbers, skipped, shadowed, okFunctions, badFunctions);
}

/* the constant tables (0x4875f0, cdecl, the holder as the argument): the buildings, effects, goods, settlers, sounds and
   vehicles, then one number and the number tables of the library names */
void CC_CDECL S4R_LuaConstantLibraries(SLuaHolder *holder)
{
    S4R_LuaRegisterConstants(holder, "Buildings", "BUILDING_", (const LuaConstant *)EXE_ADDRESS(0x005D41B8), 0x17B);
    S4R_LuaRegisterConstants(holder, "Effects", "EFFECT_", (const LuaConstant *)EXE_ADDRESS(0x005D4D90), 0x56);
    S4R_LuaRegisterConstants(holder, "Goods", "GOOD_", (const LuaConstant *)EXE_ADDRESS(0x005D5040), 0x2B);
    /* BUGS 260: only the first 67 of the 0x1B2 entries are SETTLER_ names (kept as in the original) */
    S4R_LuaRegisterConstants(holder, "Settlers", "SETTLER_", (const LuaConstant *)EXE_ADDRESS(0x005D5198), 0x1B2);
    S4R_LuaRegisterConstants(holder, "Sounds", "SOUND_", (const LuaConstant *)EXE_ADDRESS(0x005D5F28), 0x6D);
    S4R_LuaRegisterConstants(holder, "Vehicles", "VEHICLE_", (const LuaConstant *)EXE_ADDRESS(0x005D6290), 0x3B);
    S4R_LuaSetLibraryNumber(holder, "Vehicles", "FOUNDATION_CART", 1048.0);   /* the double 0x4090180000000000 */
    S4R_LuaSetLibraryNumbers(holder, "Buildings", (const LuaLibraryNumber *)EXE_ADDRESS(0x0062F708));
    S4R_LuaSetLibraryNumbers(holder, "Game", (const LuaLibraryNumber *)EXE_ADDRESS(0x0062F9C0));
    S4R_LuaSetLibraryNumbers(holder, "Goods", (const LuaLibraryNumber *)EXE_ADDRESS(0x0062FB18));
    S4R_LuaSetLibraryNumbers(holder, "Control", (const LuaLibraryNumber *)EXE_ADDRESS(0x0062CC48));
    S4R_LuaSetLibraryNumbers(holder, "Dialog", (const LuaLibraryNumber *)EXE_ADDRESS(0x0062F248));
    S4R_LuaSetLibraryNumbers(holder, "Menu", (const LuaLibraryNumber *)EXE_ADDRESS(0x0062FB90));
    S4R_LuaSetLibraryNumbers(holder, "Magic", (const LuaLibraryNumber *)EXE_ADDRESS(0x0062FD00));
    S4R_LuaSetLibraryNumbers(holder, "Events", (const LuaLibraryNumber *)EXE_ADDRESS(0x0062FE08));
    S4R_LuaSetLibraryNumbers(holder, "Settlers", (const LuaLibraryNumber *)EXE_ADDRESS(0x0062FF78));
    S4R_LuaSetLibraryNumbers(holder, "Vehicles", (const LuaLibraryNumber *)EXE_ADDRESS(0x006300C0));
}

/* the function tables (0x487750, cdecl, the holder as the argument): the commands of the libraries */
void CC_CDECL S4R_LuaFunctionLibraries(SLuaHolder *holder)
{
    S4R_LuaRegisterFunctionLibrary(holder, "Buildings", (const LuaLibraryFunction *)EXE_ADDRESS(0x0062F748));
    S4R_LuaRegisterFunctionLibrary(holder, "dbg", (const LuaLibraryFunction *)EXE_ADDRESS(0x0062F7C0));
    S4R_LuaRegisterFunctionLibrary(holder, "Debug", (const LuaLibraryFunction *)EXE_ADDRESS(0x0062F920));
    S4R_LuaRegisterFunctionLibrary(holder, "Effects", (const LuaLibraryFunction *)EXE_ADDRESS(0x0062F9B0));
    S4R_LuaRegisterFunctionLibrary(holder, "Game", (const LuaLibraryFunction *)EXE_ADDRESS(0x0062FA20));
    S4R_LuaRegisterFunctionLibrary(holder, "Goods", (const LuaLibraryFunction *)EXE_ADDRESS(0x0062FB68));
    S4R_LuaRegisterFunctionLibrary(holder, "Magic", (const LuaLibraryFunction *)EXE_ADDRESS(0x0062FD90));
    S4R_LuaRegisterFunctionLibrary(holder, "Map", (const LuaLibraryFunction *)EXE_ADDRESS(0x0062FDC0));
    S4R_LuaRegisterFunctionLibrary(holder, "Sounds", (const LuaLibraryFunction *)EXE_ADDRESS(0x0062FF68));
    S4R_LuaRegisterFunctionLibrary(holder, "Statistic", (const LuaLibraryFunction *)EXE_ADDRESS(0x0062FFF0));
    S4R_LuaRegisterFunctionLibrary(holder, "Tutorial", (const LuaLibraryFunction *)EXE_ADDRESS(0x00630038));
    S4R_LuaRegisterFunctionLibrary(holder, "Vehicles", (const LuaLibraryFunction *)EXE_ADDRESS(0x00630100));
    S4R_LuaRegisterFunctionLibrary(holder, "Settlers", (const LuaLibraryFunction *)EXE_ADDRESS(0x0062FF98));
    S4R_LuaRegisterFunctionLibrary(holder, "DarkTribe", (const LuaLibraryFunction *)EXE_ADDRESS(0x00630150));
}

}
