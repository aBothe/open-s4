/* game/movement/ship/CShipCoast.hpp - the coast recomputation of a ship cell (see CShipCoast.cpp) */
#ifndef S4R_GAME_MOVEMENT_SHIP_CSHIPCOAST_HPP
#define S4R_GAME_MOVEMENT_SHIP_CSHIPCOAST_HPP

#include "msvc6.h"
#include "game/map/MapPosition.hpp"

namespace game {
namespace movement {
namespace ship {

class CShipCoast {
public:
    /* 0x526BB0 (cdecl, one argument: the packed cell; ret 0): recomputes the coast of the cell (see CShipCoast.cpp) */
    static void Recompute(game::map::MapPosition pos);
};

}
}
}

void CC_CDECL S4R_ShipCoast_Recompute(uint32_t pos);

#endif
