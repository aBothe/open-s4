/* ScriptArgChecks.cpp - the argument checks of the script functions (ScriptArgChecks.hpp): 0x481230 and 0x481250. */
#include "s4.h"
#include "game/script/ScriptArgChecks.hpp"
#include "game/map/Landscape.hpp"

/* the team of each player: a dword per player index (0x8076DC; players with equal teams are allied, see AIConstants.hpp) */
#define SCRIPT_PLAYER_TEAM_TABLE ((const int32_t *)0x008076DC)

namespace game::script {

/* 0x481230 (cdecl, two stack arguments; plain ret): the player is in 1..8 (the unsigned value minus one is below 8) and its team
   entry is above zero. Returns al as the setg result. */
bool ScriptArgChecks::PlayerHasTeam(const char *function, uint32_t player)
{
    (void)function;
    if (player - 1u >= 8u)
        return false;
    return SCRIPT_PLAYER_TEAM_TABLE[player] > 0;
}

/* 0x481250 (cdecl, three stack arguments; plain ret): both coordinates are unsigned below the map size; the original's sbb pair
   gives the same result as the two unsigned compares. */
bool ScriptArgChecks::CellInMap(const char *function, uint32_t x, uint32_t y)
{
    (void)function;
    const uint32_t size = static_cast<uint32_t>(game::map::Landscape::Get().Size());
    return x < size && y < size;
}

}

/* hook entries: 0x481230 (cdecl, two arguments; plain ret) */
bool CC_CDECL S4R_ScriptArgChecks_PlayerHasTeam(const char *function, uint32_t player)
{
    const bool ok = game::script::ScriptArgChecks::PlayerHasTeam(function, player);
    S4R_NO_TAIL_JUMP();
    return ok;
}

/* hook entry: 0x481250 (cdecl, three arguments; plain ret) */
bool CC_CDECL S4R_ScriptArgChecks_CellInMap(const char *function, uint32_t x, uint32_t y)
{
    const bool ok = game::script::ScriptArgChecks::CellInMap(function, x, y);
    S4R_NO_TAIL_JUMP();
    return ok;
}
