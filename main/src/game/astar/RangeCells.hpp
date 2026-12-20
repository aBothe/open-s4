/* game/astar/RangeCells.hpp - RangeCells (the name is a guess): the list of the tiles around a position that lie within a radius. The
   count is a dword at +0x00 (the value of the bit-set counter, 0..31); the cells are at +0x08, eight bytes each (the tile x and y
   dwords); the cell at index count holds the terminator (-1, -1). The dword at +0x04 is never written by the original. Namespace
   game::astar. */
#ifndef S4R_RANGECELLS_HPP
#define S4R_RANGECELLS_HPP

#include "msvc6.h"

namespace game::astar {

class RangeCells {
public:
    struct Cell {
        int32_t x;  /* tile x */
        int32_t y;  /* tile y */
    };

    uint32_t count;     /* +0x00 */
    uint32_t reserved;  /* +0x04: not written by the original */
    Cell cells[32];     /* +0x08 */

    /* 0x51C3E0 (thiscall, three stack arguments: the x and y positions and the radius; ret 0xC): Fill. Walks the 5x5 tiles around
       the position, with the tile coordinates shifted right by 4 (a tile is 16 units); for each tile the distance from the position
       (AxisDistance, 0x51BCA0) decides a bit of a mask; the tiles not yet in the mask are appended to cells. Returns this. */
    RangeCells *Fill(int32_t x, int32_t y, int32_t radius);
};

}

static_assert(sizeof(game::astar::RangeCells) == 0x108, "RangeCells is a count, a reserved dword and 32 cells");

game::astar::RangeCells *CC_THISCALL S4R_RangeCells_Fill(game::astar::RangeCells *self, int32_t x, int32_t y, int32_t radius); /* 0x51C3E0 (ret 0xC) */

#endif
