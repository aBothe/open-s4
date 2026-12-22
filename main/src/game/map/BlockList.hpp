/* game/map/BlockList.hpp - the list of the 16 x 16 blocks near a position (0x51C3E0, thiscall, three arguments; ret 0xC).

   A block is the position's cell divided by 16 (x >> 4, y >> 4). Layout of the list (the caller passes its own buffer):
     +0   count (dword): the number of blocks found, at most 25
     +4   not written by the original
     +8   the blocks, two dwords each (x, y); the entry after the last one is (-1, -1)

   The original works with a 5 x 5 window of blocks around the position's block (dx and dy from -2 to 2). A block is
   skipped when it is outside the map (the map width in blocks is used for the rows too, the map is square) or when its
   centre is farther than the radius (game::map::HexDistance of the cell offsets of the block and the position). The window is
   scanned in the order dy outer, dx inner; the found blocks keep that order.

   The name is a guess from the use. */
#ifndef S4R_GAME_BLOCKLIST_HPP
#define S4R_GAME_BLOCKLIST_HPP

#include "msvc6.h"
#include "game/map/BlockCell.hpp"

namespace game {
namespace map {

class BlockList {
public:
    uint32_t count;      /* +0 */
    uint32_t reserved;   /* +4: not written by the original */
    BlockCell cells[32]; /* +8 */

    /* 0x51C3E0 (thiscall, arguments: x, y, radius; ret 0xC): fills the list for the position (x, y) and the radius; returns this */
    BlockList *Collect(int x, int y, int radius);
};

static_assert(offsetof(BlockList, cells) == 8, "BlockList cells");

}
}

/* the hook entry (thiscall, three arguments) */
game::map::BlockList *CC_THISCALL S4R_BlockList_Collect(game::map::BlockList *self, int x, int y, int radius);

#endif
