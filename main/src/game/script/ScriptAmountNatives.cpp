/**
 * @file ScriptAmountNatives.cpp
 * @brief the Lua script command "Amount" (namespace game::script): 0x480BB0
 * @details
 *   Three integer arguments are read the usual way: player (edi), type (ebx) and sub (eax). sub is set to 0 unless it is
 *   0 to 2 (signed). The result is 0 unless the player is 1 to 8 with a team above 0 (0x8076DC) and the type is 1 to 5.
 *   Then, with T = type + 6 * player:
 *     - sub == 0: the result is the word at 0x731EF8 [3T + 15] plus the word at 0x731F18 [3T] (both unsigned 16-bit);
 *     - sub 1 or 2: the result is the word at 0x731F14 [3T + sub].
 *   The result is pushed as a number (lua_pushnumber, 0x5A3C00). The word tables are not named by the original; the names
 *   below are guesses from their use.
 */

#include "game/simulation/OwnerTables.hpp"
#include "s4.h"
#include "game/CPlayerManager.hpp"
#include "game/script/CGameScriptManager.hpp"
#include "game/script/ScriptAmountNatives.hpp"
#include "game/script/ScriptIntArgument.hpp"
#include "game/script/SLuaHolder.hpp"
#include "lua/LuaCore.hpp"

namespace game::script {

namespace {

/* the Lua holder of the script manager object at 0x7792A0 (its lua member, +0x0C) */
SLuaHolder *CurrentLuaHolder()
{
    return CGameScriptManager::OfGameRun()->lua;
}

/* the word tables of the command (0x731EF8, 0x731F14, 0x731F18; the names are guesses) */
const uint16_t *AmountWordsA()
{
    return reinterpret_cast<const uint16_t *>(reinterpret_cast<const uint8_t *>(&game::simulation::OwnerTables::Instance()) + 0x00);
}

const uint16_t *AmountWordsB()
{
    return reinterpret_cast<const uint16_t *>(reinterpret_cast<const uint8_t *>(&game::simulation::OwnerTables::Instance()) + 0x1C);
}

const uint16_t *AmountWordsC()
{
    return reinterpret_cast<const uint16_t *>(reinterpret_cast<const uint8_t *>(&game::simulation::OwnerTables::Instance()) + 0x20);
}

}

/* 0x480BB0 (cdecl, plain ret; Lua name "Amount"): see the file header. */
void CC_CDECL S4R_LuaAmount(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    const int32_t player = ReadIntArgument(holder, 1);
    const int32_t type = ReadIntArgument(holder, 2);
    int32_t sub = ReadIntArgument(holder, 3);
    if (sub < 0 || sub >= 3) {
        sub = 0;
    }

    int32_t result = 0;
    if (static_cast<uint32_t>(player) - 1u <= 7u && game::CPlayerManager::Team(player) > 0 && type > 0 && type < 6) {
        const uint32_t t = static_cast<uint32_t>(type) + 6u * static_cast<uint32_t>(player);
        if (sub == 0) {
            const uint32_t a = AmountWordsA()[3u * t + 15u];
            const uint32_t b = AmountWordsC()[3u * t];
            result = static_cast<int32_t>(a + b);
        } else {
            result = static_cast<int32_t>(AmountWordsB()[3u * t + static_cast<uint32_t>(sub)]);
        }
    }

    holder->Select();
    lua::PushNumber(static_cast<double>(result));
}

}
