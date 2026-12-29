/* game/map/BlockIndex.hpp - BlockIndex (no RTTI, the name is a guess): the block of 16 by 16 cells a position lies in, as its place
   in the 64 by 64 grid of the tiling tables. The index is (y << 6) + x; a table has one entry per block and a stride per entry
   (the block byte table at 0x832828 has 2 bytes per block, the cell words at 0x83DC2C have 4 bytes per cell). The block is taken
   from the position's block fields (MapPosition::BlockX and BlockY: x >> 4 and y >> 4, y signed as the original's pos >> 20).
   Namespace game::map. 
 *   Used by `CTiling::MarkOwnerBits`, `LinkTile` and `UnlinkTile`; no hook of its own.
*/
#ifndef S4R_GAME_MAP_BLOCKINDEX_HPP
#define S4R_GAME_MAP_BLOCKINDEX_HPP

#include <stdint.h>
#include "game/map/MapPosition.hpp"

namespace game::map {

class BlockIndex {
public:
    /* the number of blocks in a row of the grid (the rows are 64 blocks apart in the table) */
    static constexpr uint32_t kRowShift = 6;
    static constexpr int32_t kColumns = 0x40;

    BlockIndex(int32_t x, int32_t y) : x_(x), y_(y) {}

    /* the block that the position lies in */
    static BlockIndex Of(MapPosition pos) { return BlockIndex(pos.BlockX(), pos.BlockY()); }

    /* the block column (x) and row (y); the row is signed like the original's position arithmetic */
    int32_t X() const { return x_; }
    int32_t Y() const { return y_; }

    /* (y << 6) + x, the entry number of the block in a table of one entry per block */
    uint32_t Index() const { return (static_cast<uint32_t>(y_) << kRowShift) + static_cast<uint32_t>(x_); }

    /* the byte offset of the entry in a table with `stride` bytes per block */
    uint32_t Offset(uint32_t stride) const { return stride * Index(); }

private:
    int32_t x_;
    int32_t y_;
};

} /* namespace game::map */

#endif
