/* game/GoalFinder.hpp - the goal finder of the kind managers (the global pointer at 0x64F0C0; it has no RTTI class in the
   rebuild). The pointer is stored at the address; Current() returns the object it points to. The object's slots are called
   by the users (slot 2 gives a goal, slot 3 the settler's position, slot 4 the transition-4 step of Landscape::SpreadTransition, slot 6 the object of a kind; the names are guesses). */
#ifndef S4R_GAME_GOALFINDER_HPP
#define S4R_GAME_GOALFINDER_HPP

#include "msvc6.h"

namespace game {

struct GoalFinder {
    /* 0x64F0C0: the pointer to the goal finder object (a guess: the object of the kind managers) */
    static void *Current() { return *reinterpret_cast<void **>(0x0064F0C0u); }
};

} /* namespace game */

#endif
