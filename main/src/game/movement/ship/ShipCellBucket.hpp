/* game/movement/ship/ShipCellBucket.hpp - one bucket of the ship registry's table A at 0x9F90B4 (ShipCellBucket, the name is a
   guess from the use). A bucket holds four packed cell ids (y << 16 | x; 0 = free slot). The fourth slot is an overflow slot: the
   neighbours in x read it (the bucket before at slot 3, the bucket after at slot 3). Namespace game::movement::ship. */
#ifndef S4R_GAME_MOVEMENT_SHIP_SHIPCELLBUCKET_HPP
#define S4R_GAME_MOVEMENT_SHIP_SHIPCELLBUCKET_HPP

#include <stdint.h>

namespace game {
namespace movement {
namespace ship {

struct ShipCellBucket {
    uint32_t slots[4];
};

static_assert(sizeof(ShipCellBucket) == 0x10, "ShipCellBucket size");

}
}
}

#endif
