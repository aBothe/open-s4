/* game/MapVisibility.hpp - the map visibility object (the fog), the global pointer at 0x66063C: the CFogging object (CFogging::Current()).
   Its vtable is used by the map code (the visibility test at slot 8, the reset at slot 4). */
#ifndef S4R_GAME_MAPVISIBILITY_HPP
#define S4R_GAME_MAPVISIBILITY_HPP

#include "msvc6.h"

namespace game::map {

inline void *MapVisibilityObject()
{
    return *reinterpret_cast<void *const *>(0x0066063Cu);
}

} /* namespace game::map */

#endif
