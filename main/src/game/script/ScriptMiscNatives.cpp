/**
 * @file ScriptMiscNatives.cpp
 * @brief two Lua script commands (namespace game::script): 0x481740 "Freeze" and 0x4817A0 "db"
 * @details
 *   Freeze (0x481740): sub esp,8; the counter at [esp+4] runs from 0 to 1000000000 and, for each of its steps, the counter
 *   at [esp] runs from 0 to 1000000000 again (both are stored in the frame). The loop body is empty. Nothing is pushed and
 *   the function returns with a plain ret. No caller reads from it: the command is reached only through the Lua table.
 *
 *   db (0x4817A0): three integer arguments, each read as the other natives read them (holder select, LuaCheckArg,
 *   lua_tonumber, _ftol). The cell (x, y) is used only when both are below the map width (0x6829A8, unsigned compares).
 *   Then, when the player is 0, the call runs; when the player is 1 to 8 (unsigned), the call runs only if its team
 *   (0x8076DC + 4 * player) is above 0. The call is the manakopter hall site search of the building lists
 *   (0x425D50, thiscall on 0x6E4F80, arguments x, y, player); its result is not read. The command pushes nothing.
 *   Guess: the Lua name "db" is short for a debug helper; the rebuild keeps the name from the table.
 */

#include "msvc6.h"
#include "game/buildings/CBuildingLists.hpp"
#include "game/CPlayerManager.hpp"
#include "game/map/Landscape.hpp"
#include "game/script/CGameScriptManager.hpp"
#include "game/script/ScriptIntArgument.hpp"
#include "game/script/ScriptMiscNatives.hpp"
#include "game/script/SLuaHolder.hpp"

namespace game::script {

namespace {

/* the Lua holder of the script manager object at 0x7792A0 (its lua member, +0x0C) */
SLuaHolder *CurrentLuaHolder()
{
    return CGameScriptManager::OfGameRun()->lua;
}

}

/* 0x481740 (cdecl, plain ret, no arguments; Lua name "Freeze"): see the file header. The counters are volatile, so the
   compiler keeps both loops. */
void CC_CDECL S4R_LuaFreeze(void)
{
    volatile uint32_t outer = 0;
    while (outer < 1000000000u) {
        volatile uint32_t inner = 0;
        while (inner < 1000000000u) {
            inner = inner + 1;
        }
        outer = outer + 1;
    }
}

/* 0x4817A0 (cdecl, plain ret, three Lua arguments; Lua name "db"): see the file header. */
void CC_CDECL S4R_LuaDb(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    const int32_t x = ReadIntArgument(holder, 1);
    const int32_t y = ReadIntArgument(holder, 2);
    const int32_t player = ReadIntArgument(holder, 3);

    const uint32_t size = static_cast<uint32_t>(game::map::Landscape::SizeGlobal());
    if (static_cast<uint32_t>(x) >= size || static_cast<uint32_t>(y) >= size) {
        return;
    }
    if (player != 0) {
        if (static_cast<uint32_t>(player) - 1u > 7u) {
            return;
        }
        if (game::CPlayerManager::Team(player) <= 0) {
            return;
        }
    }
    (void)S4R_CBuildingLists_FindManakopterSite425D50(&game::buildings::CBuildingLists::Instance(), x, y, player);
}

}
