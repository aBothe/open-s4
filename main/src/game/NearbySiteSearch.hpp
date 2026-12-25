/* game/NearbySiteSearch.hpp - 0x424940 (NearbySiteSearch.cpp): thiscall on the building lists, six stack arguments, ret 0x18.
 * Owner class: game::buildings::CBuildingLists (guess from the caller in script/ScriptLuaCommands.cpp, which passes 0x6E4F80).
 * Returns the index found by 0x424750 for the first offset (from the ring table at 0x66E5BE) whose probe 0x427610 succeeds,
 * or 0 when none does. The sixth argument selects the ring (clamped to 0..0x4A, or 0x18 when negative); argument 5 is unused. */
#ifndef S4R_GAME_NEARBYSITESEARCH_HPP
#define S4R_GAME_NEARBYSITESEARCH_HPP

#include "s4.h"
#include "game/buildings/CBuildingLists.hpp"

int32_t CC_THISCALL S4R_SearchNearbySites_424940(game::buildings::CBuildingLists *self, int32_t arg1, int32_t arg2, int32_t arg3, int32_t arg4,
                                                 int32_t arg5, int32_t arg6); /* 0x424940; ret 0x18 */

#endif
