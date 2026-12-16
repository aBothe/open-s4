/* game/ecosector/supply/SupplyPriority.hpp - SupplyPriority: one entry of a row of the supply priority table */
#ifndef S4R_SUPPLYPRIORITY_HPP
#define S4R_SUPPLYPRIORITY_HPP

#include "game/GoodKind.hpp"

namespace game::ecosector::supply {

struct SupplyPriority {
    game::simulation::GoodKind good;
    int                        priority;
};

}

#endif
