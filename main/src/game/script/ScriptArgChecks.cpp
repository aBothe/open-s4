/* ScriptArgChecks.cpp - the argument checks of the script functions (ScriptArgChecks.hpp): 0x481230 and 0x481250. */
#include "msvc6.h"
#include "game/script/ScriptArgChecks.hpp"
#include "game/map/Landscape.hpp"
#include "game/CPlayerManager.hpp"

namespace game::script {

/* 0x481230 (cdecl, two stack arguments; plain ret): the player is in 1..8 (the unsigned value minus one is below 8) and its team
   entry is above zero. Returns al as the setg result. */
bool ScriptArgChecks::PlayerHasTeam(const char *function, uint32_t player)
{
    (void)function;
    if (player - 1u >= 8u)
        return false;
    return game::CPlayerManager::Team(static_cast<int>(player)) > 0;
}

/* 0x481250 (cdecl, three stack arguments; plain ret): both coordinates are unsigned below the map size; the original's sbb pair
   gives the same result as the two unsigned compares. */
bool ScriptArgChecks::CellInMap(const char *function, uint32_t x, uint32_t y)
{
    (void)function;
    const uint32_t size = static_cast<uint32_t>(game::map::Landscape::Get().Size());
    return x < size && y < size;
}

/* 0x481270 (cdecl, two stack arguments; plain ret): setg of the second argument against zero. */
bool ScriptArgChecks::RadiusPositive(const char *function, int32_t radius)
{
    (void)function;
    return radius > 0;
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

/* hook entry: 0x481270 (cdecl, two arguments; plain ret) */
bool CC_CDECL S4R_ScriptArgChecks_RadiusPositive(const char *function, int32_t radius)
{
    const bool ok = game::script::ScriptArgChecks::RadiusPositive(function, radius);
    S4R_NO_TAIL_JUMP();
    return ok;
}
