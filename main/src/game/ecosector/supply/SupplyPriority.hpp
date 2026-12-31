/* game/ecosector/supply/SupplyPriority.hpp - SupplyPriority: one entry of a row of the supply priority table */
#pragma once

#include "game/GoodKind.hpp"

namespace game::ecosector::supply {

struct SupplyPriority {
    game::GoodKind good;
    int                        priority;
};

}
