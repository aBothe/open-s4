/* game/GoalFinder.hpp - the goal finder of the kind managers. The global pointer at 0x64F0C0 is never written and always
   holds the static object of CDarkTribe (0x0077986C; its static constructor 0x48FB20 stores the vtable 0x5D69E0), so
   Current() returns it as a CDarkTribe. The callers use its slots through the CDarkTribe wrappers (CallSlot0 to CallSlot6). */
#ifndef S4R_GAME_GOALFINDER_HPP
#define S4R_GAME_GOALFINDER_HPP

#include "game/CDarkTribe.hpp"
#include "msvc6.h"

class CDarkTribe;

namespace game {

struct GoalFinder {
    /* 0x64F0C0: the pointer to the goal finder, the static CDarkTribe object at 0x0077986C */
    static ::CDarkTribe *Current() { return reinterpret_cast<::CDarkTribe *>(&::CDarkTribe::Object()); }
};

} /* namespace game */

#endif
