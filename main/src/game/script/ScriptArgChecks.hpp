/* game/script/ScriptArgChecks.hpp - the argument checks of the Lua script functions (the class name is a guess from their job):
   the player check of Vehicles.GetFerryCargoInArea and the cell check of the same function. Both are cdecl with the name of the
   Lua function first (used only by the caller's error text) and plain ret. */
#ifndef S4R_SCRIPTARGCHECKS_HPP
#define S4R_SCRIPTARGCHECKS_HPP

#include "msvc6.h"

namespace game::script {

class ScriptArgChecks {
public:
    /* 0x481230 (cdecl, two stack arguments: the function name, the player; plain ret; returns al as a bool): the player is 1 to 8
       and has a team (the team table 0x8076DC, indexed by the player, above 0). */
    static bool PlayerHasTeam(const char *function, uint32_t player);

    /* 0x481250 (cdecl, three stack arguments: the function name, x, y; plain ret; returns al as a bool): both x and y are below the
       map size (Landscape::Size, 0x6829A8), compared as unsigned values. */
    static bool CellInMap(const char *function, uint32_t x, uint32_t y);

    /* 0x481270 (cdecl, two stack arguments: the function name, the radius; plain ret; returns al as a bool): the radius is
       above zero (signed). */
    static bool RadiusPositive(const char *function, int32_t radius);
};

}

/* the hook entries (cdecl, the arguments are popped by the caller) */
bool CC_CDECL S4R_ScriptArgChecks_PlayerHasTeam(const char *function, uint32_t player); /* 0x481230 (plain ret) */
bool CC_CDECL S4R_ScriptArgChecks_CellInMap(const char *function, uint32_t x, uint32_t y); /* 0x481250 (plain ret) */
bool CC_CDECL S4R_ScriptArgChecks_RadiusPositive(const char *function, int32_t radius); /* 0x481270 (plain ret) */

#endif
