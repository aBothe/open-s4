/**
 * @file ScriptLuaSearchCommands.cpp
 * @brief Lua search commands of the script code (namespace game::script): 0x483070, 0x483280 and 0x483A10 of S4_Main.exe.
 * @details
 *   Each argument is read with the script holder (ArgInt: Select, the type check of S4R_LuaCheckArg, lua_tonumber, the
 *   original's ftol as a C cast), in the original's order. The sixth argument of 0x483070 is optional: its presence is the
 *   raw lua_getparam test of the original (no type check), and it is read with ArgInt only when present.
 *   The building lists are CBuildingLists (FirstObject 0x426020, rebuilt); the path search is AStarTiling::FindPath (0x518730,
 *   rebuilt, called through its C++ entry). The cell maps are the rebuilt Landscape accessors: flags at 0x681CF0, cell words at
 *   0x681DFC, the map width at 0x6829A8. The owner of a cell is the low nibble of its 20-byte tile record (TileRecord::At).
 *   The records of BuildingFootprint (0x68CFB0, 0x350 bytes) are looked up by index kind + 83 * race.
 *   Named only by use (guesses): the object's dword +0x50 (a second position), the object's dword +0x14 (bit 25 is a flag), the
 *   dword +0x1EC of a footprint record (the radius), the word 0x66E5FA (the spiral's last index), the path result buffer (88
 *   bytes: the room the original's frame leaves between the buffer and the return address).
 *   The getters return the eax of their lua_pushnumber call (the Lua state pointer), as in ScriptLuaCommands.cpp.
 */

/*
 * ScriptLuaSearchCommands.cpp - the Lua commands listed above (ScriptLuaSearchCommands.hpp).
 */
#include "game/map/HexDistance.hpp"
#include "game/map/Landscape.hpp"
#include "game/map/TileRecord.hpp"
#include "game/movement/WalkTables.hpp"
#include "game/astar/AStarTiling.hpp"
#include "game/buildings/BuildingFootprint.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "game/info/CPlayerInfo.hpp"
#include "game/CPlayerManager.hpp"
#include "game/simulation/CObjectList.hpp"
#include "s4.h"
#include "lua/LuaCore.hpp"
#include "game/script/ScriptLuaSearchCommands.hpp"

#include "game/script/CGameScriptManager.hpp"
#include "game/script/ScriptHelpers.hpp"
#include "game/script/SLuaHolder.hpp"

/* the globals and fields these commands read (guesses by use; see the file comment) */
#define SCRIPT_COUNT_GLOBAL      0x007D207Cu /* the count the player arguments must stay below (also in ScriptLuaCommands.cpp) */
#define MAP_WIDTH_GLOBAL         0x006829A8u /* the map width (Landscape::SizeGlobal) */
#define SPIRAL_LAST_WORD         0x0066E5FAu /* the last spiral index of the path search (a word; not named yet) */
#define OBJECT_FLAGS_DWORD       0x14u       /* the object's dword: bit 25 is a flag of the mode test */
#define OBJECT_POSITION          0x18u       /* the object's position: x low word, y high word */
#define OBJECT_ALT_POSITION      0x50u       /* the second position, read by 0x483280 */
#define OBJECT_NEXT_WORD         0x2Au       /* the next object of the list (0 ends the chain) */
#define FOOTPRINT_RADIUS_DWORD   0x1ECu      /* the radius dword of a BuildingFootprint record (not named yet) */
#define PATH_BUFFER_BYTES        0x58u       /* the result buffer of 0x483A10: the 88 bytes left in its frame */

namespace game::script {

namespace {

SLuaHolder *CurrentLuaHolder()
{
    return CGameScriptManager::OfGameRun()->lua;
}

/* the Lua argument `index` as an int: selected, type checked, then lua_tonumber and the ftol of the original */
int ArgInt(SLuaHolder *holder, int index)
{
    holder->Select();
    S4R_LuaCheckArg(holder, index);
    return (int)lua::ToNumber(lua::GetParam(index));
}

/* pushes the number and returns the eax the original leaves (the Lua state pointer) */
int PushNumberResult(double value)
{
    lua::PushNumber(value);
    return (int)(uintptr_t)SLuaHolder::CurrentState();
}

/* a player id 1..count of the range test of the original (signed: jl 1, jge count + 1) */
bool BelowScriptCount(int id)
{
    return id >= 1 && id < (int)GAME_VAR(uint32_t, SCRIPT_COUNT_GLOBAL) + 1;
}

/* the player 1..8 with a team (the table at 0x8076DC is read by the player index) */
bool PlayerHasTeam(int player)
{
    return (uint32_t)(player - 1) <= 7u && game::CPlayerManager::Team(player) > 0;
}

/* the object of an id from the shared object table */
void *ObjectById(int id)
{
    return game::simulation::CObjectList::Instance()[id];
}

uint16_t WordAt(const void *obj, uint32_t offset)
{
    return *reinterpret_cast<const uint16_t *>(static_cast<uintptr_t>(reinterpret_cast<uintptr_t>(obj) + offset));
}

uint32_t DWordAt(const void *obj, uint32_t offset)
{
    return *reinterpret_cast<const uint32_t *>(static_cast<uintptr_t>(reinterpret_cast<uintptr_t>(obj) + offset));
}

/* the owner (player) of a cell: the low nibble of the tile record that its cell word selects */
uint32_t OwnerOfCell(uint32_t cell)
{
    const uint16_t *const cellWords = game::map::Landscape::Get().TileIds();
    return game::map::TileRecord::At(cellWords[cell]).OwningPlayer();
}

/* a cell is free for the search: no flag bit 0 in the flag byte of the cell */
bool CellFree(uint32_t cell)
{
    const uint8_t *const flags = game::map::Landscape::Get().CellFlags();
    return (flags[cell] & 1u) == 0u;
}

/* the second half of 0x483A10 (after the first cell is accepted): the spiral offsets j = 0..last around (a5, a6) are tried for a
   cell of player a4; the first one found is path-tested from the first cell. The original leaves the whole command when this
   loop runs out, so the caller returns this value either way. */
bool SecondCellRoute(int a1, int a4, int a5, int a6, int cellX, int cellY, uint32_t last, uint32_t size)
{
    const int8_t *const spiral = game::movement::WalkTables::Spiral();
    for (uint32_t j = 0; j <= last; ++j) {
        const int x2 = a5 + spiral[4 * j];
        const int y2 = a6 + spiral[4 * j + 1];
        if ((uint32_t)x2 >= size || (uint32_t)y2 >= size)
            continue;
        const uint32_t cell2 = (uint32_t)y2 * size + (uint32_t)x2;
        if (!CellFree(cell2) || OwnerOfCell(cell2) != (uint32_t)a4)
            continue;

        /* the route search: start = the first cell, goal = the second; flags a1 | 0x700; the buffer of the original's frame */
        uint8_t path[PATH_BUFFER_BYTES];
        const uint32_t start = ((uint32_t)cellY << 16) + (uint32_t)cellX;
        const uint32_t goal  = ((uint32_t)y2 << 16) + (uint32_t)x2;
        const unsigned flags = (unsigned)a1 | 0x700u;
        const int result = S4R_AStarTiling_FindPath(start, goal, path, flags);
        return result == 1;
    }
    return false;
}

} /* namespace */

/* 0x483070 (cdecl; ret 0) */
int CC_CDECL S4R_LuaCommand_483070(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    const int player = ArgInt(holder, 1);
    const int kind   = ArgInt(holder, 2);
    const int x      = ArgInt(holder, 3);
    const int y      = ArgInt(holder, 4);
    const int radius = ArgInt(holder, 5);
    int mode = 1;
    holder->Select();
    if (lua::GetParam(6) != 0)
        mode = ArgInt(holder, 6);

    bool found = false;
    const uint32_t size = static_cast<uint32_t>(game::map::Landscape::SizeGlobal());
    if ((uint32_t)x < size && (uint32_t)y < size && BelowScriptCount(player)) {
        int id = game::buildings::CBuildingLists::Instance().FirstObject(player, kind);
        while (id != 0) {
            void *obj = ObjectById(id);
            const int32_t position = (int32_t)DWordAt(obj, OBJECT_POSITION);
            const int dx = (int)(position & 0xFFFF) - x;
            const int dy = (int)(position >> 16) - y;
            const int distance = game::map::HexDistance(dx, dy);
            if (distance <= radius) {
                const uint32_t bit = (DWordAt(obj, OBJECT_FLAGS_DWORD) >> 25) & 1u;
                if (mode == 2 || bit == (mode == 1 ? 1u : 0u)) {
                    found = true;
                    break;
                }
            }
            id = WordAt(obj, OBJECT_NEXT_WORD);
        }
    }
    return PushNumberResult(found ? 1.0 : 0.0);
}

/* 0x483280 (cdecl; ret 0) */
int CC_CDECL S4R_LuaCommand_483280(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    const int player = ArgInt(holder, 1);
    const int kind   = ArgInt(holder, 2);
    const int x      = ArgInt(holder, 3);
    const int y      = ArgInt(holder, 4);

    bool found = false;
    const uint32_t size = static_cast<uint32_t>(game::map::Landscape::SizeGlobal());
    if ((uint32_t)x < size && (uint32_t)y < size && BelowScriptCount(player)) {
        /* the footprint record of kind + 83 * race (the race is the player's word of 0x30 bytes) */
        const uint32_t race = (uint32_t)game::CPlayerManager::Info(player).race;
        const uint32_t entry = (uint32_t)kind + 83u * race;
        const game::buildings::BuildingFootprint &record = game::buildings::BuildingFootprint::At(entry);
        const int32_t radius = (int32_t)DWordAt(&record, FOOTPRINT_RADIUS_DWORD);

        int id = game::buildings::CBuildingLists::Instance().FirstObject(player, kind);
        while (id != 0) {
            void *obj = ObjectById(id);
            const int32_t position = (int32_t)DWordAt(obj, OBJECT_ALT_POSITION);
            const int dx = (int)(position & 0xFFFF) - x;
            const int dy = (int)(position >> 16) - y;
            if (game::map::HexDistance(dx, dy) < radius) {
                found = true;
                break;
            }
            id = WordAt(obj, OBJECT_NEXT_WORD);
        }
    }
    return PushNumberResult(found ? 1.0 : 0.0);
}

/* 0x483A10 (cdecl; ret 0): the first cell is the spiral offset i = 0..last around (a2, a3) with the owner a1 and no flag; the
   first such cell goes to SecondCellRoute, which decides the result (the original leaves the loop there in every case) */
int CC_CDECL S4R_LuaCommand_483A10(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    const int a1 = ArgInt(holder, 1);
    const int a4 = ArgInt(holder, 4);
    const int a2 = ArgInt(holder, 2);
    const int a3 = ArgInt(holder, 3);
    const int a5 = ArgInt(holder, 5);
    const int a6 = ArgInt(holder, 6);

    bool found = false;
    const uint32_t size = static_cast<uint32_t>(game::map::Landscape::SizeGlobal());
    if (PlayerHasTeam(a1) && PlayerHasTeam(a4) && game::CPlayerManager::Team(a1) == game::CPlayerManager::Team(a4) &&
        (uint32_t)a2 < size && (uint32_t)a3 < size && (uint32_t)a5 < size && (uint32_t)a6 < size) {
        const uint32_t last = GAME_VAR(uint16_t, SPIRAL_LAST_WORD);
        const int8_t *const spiral = game::movement::WalkTables::Spiral();
        for (uint32_t i = 0; i <= last; ++i) {
            const int cellX = a2 + spiral[4 * i];
            const int cellY = a3 + spiral[4 * i + 1];
            if ((uint32_t)cellX >= size || (uint32_t)cellY >= size)
                continue;
            const uint32_t cell = (uint32_t)cellY * size + (uint32_t)cellX;
            if (!CellFree(cell) || OwnerOfCell(cell) != (uint32_t)a1)
                continue;
            found = SecondCellRoute(a1, a4, a5, a6, cellX, cellY, last, size);
            break;
        }
    }
    return PushNumberResult(found ? 1.0 : 0.0);
}

} /* namespace game::script */
