/* game/movement/WalkCellList.hpp - the cell list entry of the walkers: a head id and a count per cell and group
   (the table at 0x9A4690, read and written by CWalking.cpp; the accessor is WalkTables::CellLists()). */
#ifndef S4R_WALKCELLLIST_HPP
#define S4R_WALKCELLLIST_HPP

#include <stdint.h>

namespace game::movement {

struct WalkCellList {
    uint16_t head;
    int16_t  count;   /* the count is a short */
};

} /* namespace game::movement */

#endif
