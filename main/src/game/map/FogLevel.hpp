/* game/FogLevel.hpp - FogLevel */
#ifndef S4R_GAME_FOGLEVEL_HPP
#define S4R_GAME_FOGLEVEL_HPP

#include "msvc6.h"

namespace game::map {

/* The 3-bit levels of a fog byte. Only the values used by the rebuilt code are named: 0 is what the fill gives for a
   nonzero argument, 7 what it gives for zero (FillLevels), 3 what the stamp sets, and a level below 3 is visible
   (IsCellVisible). The names fogged/unfogged/revealed are not assigned to them yet. */
enum FogLevel {
    FogLevelZero = 0,
    FogLevelVisibleLimit = 3, /* a level below this counts as visible */
    FogLevelMax = 7,
};

} /* namespace game::map */

#endif
