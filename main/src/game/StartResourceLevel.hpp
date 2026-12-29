/* game/StartResourceLevel.hpp - the goods a player starts with: settings +0x28 ("Resources=" of the internet game file
   holds the value - 1). The start resource script runs CreateStartResourcesFew / Medium / Many for 1 / 2 / 3. */
#ifndef S4R_GAME_STARTRESOURCELEVEL_HPP
#define S4R_GAME_STARTRESOURCELEVEL_HPP

namespace game {

enum class StartResourceLevel : int {
    None = 0,   /* the map settings screen with no map selected */
    Few = 1,
    Medium = 2,
    Many = 3,
};

}

#endif
