/* game/movement/ship/CShipMark.hpp - the cell marking of the ship word table (see CShipMark.cpp) */
#ifndef S4R_GAME_MOVEMENT_SHIP_CSHIPMARK_HPP
#define S4R_GAME_MOVEMENT_SHIP_CSHIPMARK_HPP

#include "msvc6.h"
#include "game/map/MapPosition.hpp"

namespace game {
namespace movement {
namespace ship {

class CShipMark {
public:
    /* 0x526AE0 (cdecl, one argument: the packed cell; ret 0): marks the cell (bit 11) and updates its neighbours' low bytes */
    static void MarkCell(game::map::MapPosition cell);
};

}
}
}

void CC_CDECL S4R_ShipMark_MarkCell(uint32_t cell);

#endif
