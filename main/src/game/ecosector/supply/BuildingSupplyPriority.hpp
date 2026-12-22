/* game/ecosector/supply/BuildingSupplyPriority.hpp - BuildingSupplyPriority: the priority with which one kind of building is
   supplied with a good, as CBuildingSupplyPriority hands it out for a good (name is a guess) */
#ifndef S4R_BUILDINGSUPPLYPRIORITY_HPP
#define S4R_BUILDINGSUPPLYPRIORITY_HPP

#include "game/BuildingKind.hpp"

namespace game::ecosector::supply {

struct BuildingSupplyPriority {
    game::simulation::BuildingKind building;
    uint16_t                       pad02;    /* the original stores the building as a dword */
    int                            priority;
};

static_assert(sizeof(BuildingSupplyPriority) == 8, "BuildingSupplyPriority is 8 bytes");

}

#endif
