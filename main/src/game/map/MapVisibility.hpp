/* game/MapVisibility.hpp - the map visibility object (the fog), the global pointer at 0x66063C: the CFogging object (CFogging::Current()).
   Its vtable is used by the map code (the visibility test at slot 8, the reset at slot 4). */
#ifndef S4R_GAME_MAPVISIBILITY_HPP
#define S4R_GAME_MAPVISIBILITY_HPP

#include "msvc6.h"
#include "game/map/CFogging.hpp"

namespace game::map {

inline void *MapVisibilityObject()
{
    return game::map::CFogging::Current();
}

} /* namespace game::map */

#endif
