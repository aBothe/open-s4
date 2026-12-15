/* game/map/CellCoord.hpp - a cell position kept as two separate dwords (x, then y), the form the dark tribe's attack agent stores
   (+0x34, +0x38), saves and hands to the original finder functions as two dword pointers. MapPosition is the same position packed
   into one dword (y << 16 | x). */
#ifndef S4R_GAME_MAP_CELLCOORD_HPP
#define S4R_GAME_MAP_CELLCOORD_HPP

#include "msvc6.h"
#include "game/map/MapPosition.hpp"

namespace game::map {

struct CellCoord {
    uint32_t x; /* the cell x */
    uint32_t y; /* the cell y */

    /* the packed position, as the original computes it: (y << 16) + x */
    MapPosition Packed() const { return MapPosition::Pack(static_cast<int>(x), static_cast<int>(y)); }
};

static_assert(sizeof(CellCoord) == 8, "a cell coordinate pair is two dwords");

} /* namespace game::map */

#endif
