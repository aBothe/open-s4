/* MapTerrain.hpp - functions on the landscape grid (GroundCell). Static: the grid is a global. The names are guesses
 * from what the functions compute. */
#ifndef S4E_WORLD_MAPTERRAIN_HPP
#define S4E_WORLD_MAPTERRAIN_HPP

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace world {

class MapTerrain {
public:
    /* 0x41DF50 (cdecl, three counter pointers, set to 0 first; ret; no caller reads eax): makes water flat and land at
     * least 1 high, then changes heights until no cell is too far from its four upper and lower neighbours. Each change
     * is counted in one of the three counters. */
    static void CC_CDECL SettleHeights(int32_t *tooSteepOneSide, int32_t *tooSteepBothSides, int32_t *noRoom);

    /* 0x41E140 (cdecl, seven arguments; ret): the highest and lowest height of the two neighbours in the row above
     * (x - 1, x) and in the row below (x, x + 1) of the cell. Without neighbours both values are the cell's own height. */
    static void CC_CDECL NeighbourHeightRanges(int32_t cell, int32_t x, int32_t y, uint8_t *highestAbove,
                                               uint8_t *lowestAbove, uint8_t *highestBelow, uint8_t *lowestBelow);

    /* 0x41DD00 (cdecl, five arguments; ret): as above, the lowest only, ignoring heights from 0xE1 up. */
    static void CC_CDECL LowestNeighbourHeights(int32_t cell, int32_t x, int32_t y, uint8_t *lowestAbove,
                                                uint8_t *lowestBelow);

    /* 0x41DE20 (cdecl, five arguments; ret): as above, the highest only. */
    static void CC_CDECL HighestNeighbourHeights(int32_t cell, int32_t x, int32_t y, uint8_t *highestAbove,
                                                 uint8_t *highestBelow);

    /* 0x41F010 (cdecl, x, y, cell; ret; returns 1 or 0): whether fewer than three of the six neighbours have a landscape
     * type from 0x60 to 0x63 (guess: river) and no two of them are next to each other. Leaves one flag per neighbour in
     * the six dwords at 0x474C0C. */
    static int32_t CC_CDECL CanExtendRiver(int32_t x, int32_t y, int32_t cell);
};

} // namespace world
} // namespace editor

#endif
