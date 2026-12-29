/* game/buildings/BuildingCount.hpp - the number of buildings of one player and building type (an entry of CBuildingLists::counts) */
#ifndef S4R_GAME_BUILDINGCOUNT_HPP
#define S4R_GAME_BUILDINGCOUNT_HPP

#include <stdint.h>

namespace game::buildings {

/* 0x424750 counts a new building as under construction or finished; 0x424A40 takes it off the one that the role's
   vtable slot 28 names. 0x4261D0 returns one of the two or their sum. */
struct BuildingCount {
    int32_t underConstruction; /* +0 */
    int32_t finished;          /* +4 */
};

static_assert(sizeof(BuildingCount) == 8, "BuildingCount is two dwords");

} /* namespace game::buildings */

#endif
