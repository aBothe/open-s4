/* game/map/BlockList.cpp - the list of the 16 x 16 blocks near a position (see BlockList.hpp).
   `game::map::BlockList::Collect` (0x51C3E0, thiscall with x, y and radius; ret 0xC): the output is a count at +0 and (x, y) entries
   from +8 ending with (-1, -1). It takes a 5 x 5 block window, cut at the map edges, and the distance test is `game::map::HexDistance`.
   The map is treated as square, as the original does. The name is a guess from the use. Its only caller, 0x51CA50, is not rebuilt yet.
   Checked: checkrets 0 mismatches; the romans1 seed trace is identical with the hook left out (6 of 6 lines; once a run showed 7 lines
   against 6 compared, not seen again in two reruns). random-map.ps1 runs through. Not logged in a test run. */
#include "game/map/Landscape.hpp"
#include "msvc6.h"
#include "game/map/BlockList.hpp"
#include "game/map/HexDistance.hpp"
#include "game/map/BlockCell.hpp"

namespace game {
namespace map {

/* 0x51C3E0 (thiscall, arguments: x, y, radius; ret 0xC).

   The presence bits: the low five bits of the work value are the count; bit 5 + k (k = 5 * (dy + 2) + (dx + 2)) marks the
   window cell k as done. Cells that are outside the map are marked first (the edge masks below), then a cell whose centre
   is farther than the radius is marked, and every cell that is not marked is added. */
BlockList *BlockList::Collect(int x, int y, int radius)
{
    const int bx = x >> 4;
    const int by = y >> 4;
    const int fx = x & 0xF;
    const int fy = y & 0xF;
    const int w = game::map::Landscape::Get().Size() >> 4;

    uint32_t bits = 0;

    /* the columns outside the map: the left ones when bx <= 1, the right ones when bx >= w - 2 */
    if (bx <= 1) {
        bits = (bx != 1 ? 0x4210840u : 0u) + 0x2108420u;
    } else if (bx >= w - 2) {
        bits = (bx != w - 2 ? 0x10842100u : 0u) + 0x21084200u;
    }

    /* the rows outside the map: the top ones when by <= 1, the bottom ones when by >= w - 2 */
    if (by <= 1) {
        bits |= (by != 1 ? 0x7C00u : 0u) + 0x3E0u;
    } else if (by >= w - 2) {
        bits |= (by != w - 2 ? 0x1F00000u : 0u) + 0x3E000000u;
    }

    for (int dy = -2; dy <= 2; ++dy) {
        for (int dx = -2; dx <= 2; ++dx) {
            const uint32_t bit = 1u << (5 + 5 * (dy + 2) + (dx + 2));
            /* the offset (in cells) of the block's centre from the position, in one axis */
            const int ox = dx == 0 ? fx : (dx > 0 ? dx * 16 : dx * 16 + 15);
            const int oy = dy == 0 ? fy : (dy > 0 ? dy * 16 : dy * 16 + 15);
            const int distance = game::map::HexDistance(ox - fx, oy - fy);
            if (distance > radius)
                bits |= bit;
            if (bits & bit)
                continue;
            BlockCell &cell = cells[bits & 0x1F];
            cell.x = bx + dx;
            cell.y = by + dy;
            ++bits;
        }
    }

    count = bits & 0x1F;
    cells[count].x = -1;
    cells[count].y = -1;
    return this;
}

}
}

/* hook entry: 0x51C3E0 (see BlockList::Collect) */
game::map::BlockList *CC_THISCALL S4R_BlockList_Collect(game::map::BlockList *self, int x, int y, int radius)
{
    game::map::BlockList *const result = self->Collect(x, y, radius);
    S4R_NO_TAIL_JUMP();
    return result;
}
