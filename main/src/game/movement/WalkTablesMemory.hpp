/* game/movement/WalkTablesMemory.hpp - the memory of the walkers' global tables, 0x9A4174 to 0x9F8CAB in the original, as
 * one block with the original layout: the cell records are read before their first row and past their last. */
#ifndef S4R_WALKTABLESMEMORY_HPP
#define S4R_WALKTABLESMEMORY_HPP

#include <stdint.h>

namespace game::movement {

struct WalkTablesMemory {
    static const uint32_t ROW_BYTES = 64 * 0x14;   /* 64 cells of five entries */

    int typeValueA[6];                      /* 0x9A4174 */
    uint32_t unknown018;
    uint8_t cellRows[66][ROW_BYTES];        /* 0x9A4190: a guard row, 64 rows, a guard row */
    int typeValueB[0x46];                   /* 0x9B8B90 */
    uint32_t unknownB8;
    uint32_t idPositions[0x10000];          /* 0x9B8CAC */

    /* the first cell of the second row, 0x9A4690 in the original */
    uint8_t *FirstCell() { return cellRows[1]; }

    static WalkTablesMemory &Instance() { static WalkTablesMemory memory{}; return memory; }
};
static_assert(sizeof(WalkTablesMemory) == 0x54B38, "0x9A4174 to 0x9F8CAC");

} /* namespace game::movement */

#endif
