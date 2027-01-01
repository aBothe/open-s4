/**
 * @file ScriptSettlerNatives.cpp
 * @brief Lua script commands about the settlers (namespace game::script): 0x47FAE0 "AddSettlers"
 * @details
 *   AddSettlers (0x47FAE0) reads five integer arguments (x, y, player, kind, count), each with the holder select, the
 *   argument check and the truncation of the other natives. It then tests, in this order:
 *     - x and y are both below the map width (0x6829A8, unsigned compares);
 *     - player is 1 to 8 (unsigned) and its team (0x8076DC + 4 * player) is above 0;
 *     - kind is above 0 and below 0x43 (signed);
 *     - count is above 0 and at most 0x3E8 (signed).
 *   When all tests pass, CSettlers::PlaceOrder (0x455370, thiscall on the settler manager at 0x72C450) is called with
 *   x, y, player, kind, left = count and addCount = 1. The original does not read the number that the call returns, and the
 *   command pushes nothing; the rebuild keeps the call and drops the result.
 */

#include "msvc6.h"
#include "game/CPlayerManager.hpp"
#include "game/map/Landscape.hpp"
#include "game/script/CGameScriptManager.hpp"
#include "game/script/ScriptIntArgument.hpp"
#include "game/script/ScriptSettlerNatives.hpp"
#include "game/script/SLuaHolder.hpp"
#include "game/simulation/CSettlers.hpp"

namespace game::script {

namespace {

/* the Lua holder of the script manager object at 0x7792A0 (its lua member, +0x0C) */
SLuaHolder *CurrentLuaHolder()
{
    return CGameScriptManager::OfGameRun()->lua;
}

}

/* 0x47FAE0 (cdecl, plain ret, five Lua arguments; Lua name "AddSettlers"): see the file header. */
void CC_CDECL S4R_LuaAddSettlers(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    const int32_t x = ReadIntArgument(holder, 1);
    const int32_t y = ReadIntArgument(holder, 2);
    const int32_t player = ReadIntArgument(holder, 3);
    const int32_t kind = ReadIntArgument(holder, 4);
    const int32_t count = ReadIntArgument(holder, 5);

    const uint32_t size = static_cast<uint32_t>(game::map::Landscape::SizeGlobal());
    if (static_cast<uint32_t>(x) >= size || static_cast<uint32_t>(y) >= size) {
        return;
    }
    if (static_cast<uint32_t>(player) - 1u > 7u) {
        return;
    }
    if (game::CPlayerManager::Team(player) <= 0) {
        return;
    }
    if (kind <= 0 || kind >= 0x43) {
        return;
    }
    if (count <= 0 || count > 0x3E8) {
        return;
    }
    (void)game::simulation::CSettlers::Instance().PlaceOrder(x, y, player, kind, count, 1);
}

}
