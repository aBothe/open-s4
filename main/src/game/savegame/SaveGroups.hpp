/* game/savegame/SaveGroups.hpp - the object at 0x62C8DC that CSavegame writes as the GROUPS chunk (0x86). The struct is
 * new: no class owns the address. Other rebuilt files read the same address as their manager (CNetInputProcessor, the
 * roles, CMapObjectMgr_Kill, CInputProcessor_Slots); those still use their own macros or casts. Holds only static accessors. */
#ifndef S4R_SAVEGROUPS_HPP
#define S4R_SAVEGROUPS_HPP

#include "msvc6.h"

namespace game::savegame {

struct SaveGroups {
    /* 0x62C8DC: the pointer stored there (GAME_VAR(void *, ...)) */
    static void *&Current() { return GAME_VAR(void *, 0x0062C8DC); }
};

} /* namespace game::savegame */

#endif
