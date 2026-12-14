/* game/movement/ship/CShipCoastMap.hpp - the ship coast map: the temporary buffer of the map initializer 0x526790 and its border
   routines 0x526710 (FillRow) and 0x526750 (FillColumn). See CShipCoastMap.cpp. */
#ifndef S4R_GAME_MOVEMENT_SHIP_CSHIPCOASTMAP_HPP
#define S4R_GAME_MOVEMENT_SHIP_CSHIPCOASTMAP_HPP

#include "msvc6.h"

namespace game {
namespace movement {
namespace ship {

class CShipCoastMap {
public:
    /* 0x526710 (cdecl, buffer and row; ret 0): the s cells of one row, s = W + 4 */
    static void FillRow(uint8_t *buffer, int row);
    /* 0x526750 (cdecl, buffer and start; ret 0): the s cells of one column, from start with step s */
    static void FillColumn(uint8_t *buffer, int start);
    /* 0x526790 (cdecl, no arguments; ret 0): the map initializer, see CShipCoastMap.cpp */
    static void Build();
};

}
}
}

void CC_CDECL S4R_ShipCoastMap_FillRow(uint8_t *buffer, int row);
void CC_CDECL S4R_ShipCoastMap_FillColumn(uint8_t *buffer, int start);
void CC_CDECL S4R_ShipCoastMap_Build();

#endif
