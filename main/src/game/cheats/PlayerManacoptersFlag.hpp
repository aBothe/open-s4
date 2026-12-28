/* game/cheats/PlayerManacoptersFlag.hpp - not in the original: the build flag of the player manacopters (the cheat
   "!manacopter", see PlayerManacopters.hpp). On by default; $env:S4R_DEFINES='-DS4R_PLAYER_MANACOPTERS=0' before
   build.cmd leaves them out. A file that tests the flag includes this header: an undefined macro would count as 0. */
#ifndef S4R_PLAYERMANACOPTERSFLAG_HPP
#define S4R_PLAYERMANACOPTERSFLAG_HPP

#ifndef S4R_PLAYER_MANACOPTERS
#define S4R_PLAYER_MANACOPTERS 1
#endif

#endif
