/* game/movement/ship/ShipMark.hpp - the cell marking of the ship word table (see ShipMark.cpp) */
#ifndef S4R_SHIPMARK_HPP
#define S4R_SHIPMARK_HPP

#include "msvc6.h"

namespace game {
namespace movement {
namespace ship {

class CShipMark {
public:
    /* 0x526AE0 (cdecl, one argument: the packed cell; ret 0): marks the cell (bit 11) and updates its neighbours' low bytes */
    static void MarkCell(game::MapPosition cell);
};

}
}
}

void CC_CDECL S4R_ShipMark_MarkCell(uint32_t cell);

#endif
