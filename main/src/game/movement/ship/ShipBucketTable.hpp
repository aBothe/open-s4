/* game/movement/ship/ShipBucketTable.hpp - the ship buckets of the map, 0x9F8CB4 to 0xA094B3 in the original: 64 x 64
 * buckets with a guard row before and after them. */
#ifndef S4R_SHIPBUCKETTABLE_HPP
#define S4R_SHIPBUCKETTABLE_HPP

#include "game/movement/ship/ShipCellBucket.hpp"
#include "msvc6.h"

namespace game::movement::ship {

struct ShipBucketTable {
    ShipCellBucket rowBefore[64];
    ShipCellBucket buckets[64 * 64];
    ShipCellBucket rowAfter[64];

    static ShipBucketTable &Instance() { static ShipBucketTable table{}; return table; }
};
static_assert(sizeof(ShipBucketTable) == 0x10800, "0x4200 dwords");

} /* namespace game::movement::ship */

#endif
