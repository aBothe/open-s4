/* game/cheats/PlayerManacoptersFlag.hpp - not in the original: the build flag of the player manacopters (the cheat
   "!manacopter", see PlayerManacopters.hpp). On by default; $env:S4R_DEFINES='-DS4R_PLAYER_MANACOPTERS=0' before
   build.cmd leaves them out; S4R_NON_ORIGINAL_CHEATS=0
   (NonOriginalCheatsFlag.hpp) does too. A file that tests the flag includes this header: an undefined macro would count
   as 0. */
#ifndef S4R_PLAYERMANACOPTERSFLAG_HPP
#define S4R_PLAYERMANACOPTERSFLAG_HPP

#include "game/cheats/NonOriginalCheatsFlag.hpp"

#if !S4R_NON_ORIGINAL_CHEATS
#undef S4R_PLAYER_MANACOPTERS
#define S4R_PLAYER_MANACOPTERS 0
#elif !defined(S4R_PLAYER_MANACOPTERS)
#define S4R_PLAYER_MANACOPTERS 1
#endif

#endif
