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
#include "game/BuildingInfoOnce.hpp"
#include "game/CTutorial.hpp"
#include "game/SettlerFrameCheck.hpp"
#include "game/map/CFogging.hpp"
#include "game/map/CTiling.hpp"
#include "game/script/ScriptAmountNatives.hpp"
#include "game/script/ScriptDebugAccessViolation.hpp"
#include "game/script/ScriptDebugOlNatives.hpp"
#include "game/script/ScriptDebugProfile.hpp"
#include "game/script/ScriptDebugSetConfig.hpp"
#include "game/script/ScriptEventNatives.hpp"
#include "game/script/ScriptFlyingNatives.hpp"
#include "game/script/ScriptLuaCellCommands.hpp"
#include "game/script/ScriptLuaCommands.hpp"
#include "game/script/ScriptLuaCommandsMore.hpp"
#include "game/script/ScriptLuaNatives.hpp"
#include "game/script/ScriptLuaSearchCommands.hpp"
#include "game/script/ScriptMiscNatives.hpp"
#include "game/script/ScriptNumberCommands.hpp"
#include "game/script/ScriptNumberCommandsRest.hpp"
#include "game/script/ScriptPileNatives.hpp"
#include "game/script/ScriptPlayerLostNatives.hpp"
#include "game/script/ScriptPlayerNatives.hpp"
#include "game/script/ScriptPointEvent.hpp"
#include "game/script/ScriptScreenNatives.hpp"
#include "game/script/ScriptSettlerAreaNatives.hpp"
#include "game/script/ScriptSettlerFerryNatives.hpp"
#include "game/script/ScriptSettlerKillNatives.hpp"
#include "game/script/ScriptSettlerNatives.hpp"
#include "game/script/ScriptTeamNatives.hpp"
#include "game/script/ScriptTutorialNatives.hpp"
#include "game/script/ScriptVehicleNatives.hpp"
#include "game/script/ScriptWaitDialogNatives.hpp"
#include "game/simulation/CMapObjectMgr_DebugDump.hpp"
#include "game/unnamed/UnnamedStaticInitialisers.hpp"
#include "game/unnamed/UnownedBuildingInfoStatics_Sweep1.hpp"
#include "util/SyncRingsDump.hpp"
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

/* the commands of the tables that are too short to be hooked (one call, or nothing) */
namespace {
void CC_CDECL DoNothing() {} /* 0x482B90, 0x482BA0, 0x482C30, 0x482CD0, 0x482C40 */
/* 0x482B50: slot 20 of the tiling object, with 0 */
void CC_CDECL CheckBlocking()
{
    game::map::CTiling *const tiling = game::map::CTiling::Current();
    reinterpret_cast<void(CC_THISCALL *)(void *, int32_t)>(VFUNC(tiling, 20))(tiling, 0);
}
void CC_CDECL CheckGfxFrames() { S4R_CheckGfxSettlerFrames(); }                              /* 0x482B60 */
void CC_CDECL ReloadBuildingInfo() { S4R_LoadBuildingInfoOnce_420B10(&S4R_BuildingInfoOnceObject, 1); } /* 0x481790 */
/* 0x484620: slot 12 of the fogging object */
void CC_CDECL ResetFogging()
{
    game::map::CFogging *const fogging = game::map::CFogging::Current();
    reinterpret_cast<void(CC_THISCALL *)(void *)>(VFUNC(fogging, 12))(fogging);
}
void CC_CDECL EnableAllControls() { S4R_CTutorial_ClearStateTables(); }                      /* 0x486F70 */
void CC_CDECL DeleteWorldCursor() { S4R_CTutorial_ReleaseHandle(&CTutorial::Instance()); } /* 0x487310 */
} /* namespace */

#include "game/script/ScriptLibraryFunctions.inc"

/* a number entry of a library table: the name, then the value as a double at +8 (0x47f540 pushes its two dwords) */
struct LuaLibraryNumber {
    const char *name;
    uint32_t    pad4;
    double      value;
};
static_assert(sizeof(LuaLibraryNumber) == 0x10, "LuaLibraryNumber");

#include "game/script/ScriptLibraryNumbers.inc"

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

#include "game/script/ScriptLibraryConstants.inc"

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
        {"Buildings", "BUILDING_", kBuildingsConstants, 0x17B}, {"Effects", "EFFECT_", kEffectsConstants, 0x56},
        {"Goods", "GOOD_", kGoodsConstants, 0x2B},          {"Settlers", "SETTLER_", kSettlersConstants, 0x1B2},
        {"Sounds", "SOUND_", kSoundsConstants, 0x6D},        {"Vehicles", "VEHICLE_", kVehiclesConstants, 0x3B},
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
        {"Buildings", kBuildingsNumbers}, {"Game", kGameNumbers},
        {"Goods", kGoodsNumbers},     {"Control", kControlNumbers},
        {"Dialog", kDialogNumbers},    {"Menu", kMenuNumbers},
        {"Magic", kMagicNumbers},     {"Events", kEventsNumbers},
        {"Settlers", kSettlersNumbers},  {"Vehicles", kVehiclesNumbers},
    };
    for (const NumberTable &t : numberTables)
        for (const LuaLibraryNumber *e = t.table; e->name; e++) {
            double got = 0;
            LuaReadNumber(t.lib, e->name, &got);
            if (got == e->value) okNumbers++; else { badNumbers++; if (badNumbers <= 8) S4R_Log("lua check bad: %s.%s got %d expected %d", t.lib, e->name, (int)got, (int)e->value); }
        }
    struct FunctionTable { const char *lib; const LuaLibraryFunction *table; };
    const FunctionTable functionTables[] = {
        {"Buildings", kBuildingsFunctions}, {"dbg", kDbgFunctions},
        {"Debug", kDebugFunctions},     {"Effects", kEffectsFunctions},
        {"Game", kGameFunctions},      {"Goods", kGoodsFunctions},
        {"Magic", kMagicFunctions},     {"Map", kMapFunctions},
        {"Sounds", kSoundsFunctions},    {"Statistic", kStatisticFunctions},
        {"Tutorial", kTutorialFunctions},  {"Vehicles", kVehiclesFunctions},
        {"Settlers", kSettlersFunctions},  {"DarkTribe", kDarkTribeFunctions},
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
    S4R_LuaRegisterConstants(holder, "Buildings", "BUILDING_", kBuildingsConstants, 0x17B);
    S4R_LuaRegisterConstants(holder, "Effects", "EFFECT_", kEffectsConstants, 0x56);
    S4R_LuaRegisterConstants(holder, "Goods", "GOOD_", kGoodsConstants, 0x2B);
    /* BUGS 260: only the first 67 of the 0x1B2 entries are SETTLER_ names (kept as in the original) */
    S4R_LuaRegisterConstants(holder, "Settlers", "SETTLER_", kSettlersConstants, 0x1B2);
    S4R_LuaRegisterConstants(holder, "Sounds", "SOUND_", kSoundsConstants, 0x6D);
    S4R_LuaRegisterConstants(holder, "Vehicles", "VEHICLE_", kVehiclesConstants, 0x3B);
    S4R_LuaSetLibraryNumber(holder, "Vehicles", "FOUNDATION_CART", 1048.0);   /* the double 0x4090180000000000 */
    S4R_LuaSetLibraryNumbers(holder, "Buildings", kBuildingsNumbers);
    S4R_LuaSetLibraryNumbers(holder, "Game", kGameNumbers);
    S4R_LuaSetLibraryNumbers(holder, "Goods", kGoodsNumbers);
    S4R_LuaSetLibraryNumbers(holder, "Control", kControlNumbers);
    S4R_LuaSetLibraryNumbers(holder, "Dialog", kDialogNumbers);
    S4R_LuaSetLibraryNumbers(holder, "Menu", kMenuNumbers);
    S4R_LuaSetLibraryNumbers(holder, "Magic", kMagicNumbers);
    S4R_LuaSetLibraryNumbers(holder, "Events", kEventsNumbers);
    S4R_LuaSetLibraryNumbers(holder, "Settlers", kSettlersNumbers);
    S4R_LuaSetLibraryNumbers(holder, "Vehicles", kVehiclesNumbers);
}

/* the function tables (0x487750, cdecl, the holder as the argument): the commands of the libraries */
void CC_CDECL S4R_LuaFunctionLibraries(SLuaHolder *holder)
{
    S4R_LuaRegisterFunctionLibrary(holder, "Buildings", kBuildingsFunctions);
    S4R_LuaRegisterFunctionLibrary(holder, "dbg", kDbgFunctions);
    S4R_LuaRegisterFunctionLibrary(holder, "Debug", kDebugFunctions);
    S4R_LuaRegisterFunctionLibrary(holder, "Effects", kEffectsFunctions);
    S4R_LuaRegisterFunctionLibrary(holder, "Game", kGameFunctions);
    S4R_LuaRegisterFunctionLibrary(holder, "Goods", kGoodsFunctions);
    S4R_LuaRegisterFunctionLibrary(holder, "Magic", kMagicFunctions);
    S4R_LuaRegisterFunctionLibrary(holder, "Map", kMapFunctions);
    S4R_LuaRegisterFunctionLibrary(holder, "Sounds", kSoundsFunctions);
    S4R_LuaRegisterFunctionLibrary(holder, "Statistic", kStatisticFunctions);
    S4R_LuaRegisterFunctionLibrary(holder, "Tutorial", kTutorialFunctions);
    S4R_LuaRegisterFunctionLibrary(holder, "Vehicles", kVehiclesFunctions);
    S4R_LuaRegisterFunctionLibrary(holder, "Settlers", kSettlersFunctions);
    S4R_LuaRegisterFunctionLibrary(holder, "DarkTribe", kDarkTribeFunctions);
}

}
