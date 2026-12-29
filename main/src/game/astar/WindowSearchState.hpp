/* game/astar/WindowSearchState.hpp - the ship search object, the open list and the cell records of the window search
 * (CAStar64), 0x8079D8 to 0x81F9E7 in the original, one block: an open list that grows past its items runs on into the
 * members behind it. */
#ifndef S4R_GAME_ASTAR_WINDOWSEARCHSTATE_HPP
#define S4R_GAME_ASTAR_WINDOWSEARCHSTATE_HPP

#include <stdint.h>
#include <stddef.h>

namespace game::astar {

struct WindowSearchState {
    static constexpr uint32_t kCellCount = 0x2000;

    uint8_t  ship[4];                          /* the CAStar64Ship object */
    uint32_t unknown4;
    uint8_t  open[4 + 8 * kCellCount];         /* the util::MinHeap: the count, then the items */
    uint32_t startCell;
    uint32_t records[kCellCount];              /* cost << 8 | direction, bit 7 is "closed" */

    static WindowSearchState &Instance() { static WindowSearchState state{}; return state; } /* 0x8079D8 */
};

static_assert(sizeof(WindowSearchState) == 0x18010, "WindowSearchState size");
static_assert(offsetof(WindowSearchState, startCell) == 0x1000C, "startCell");

} // namespace game::astar

#endif
