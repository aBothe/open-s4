/* HeightSmoothing.hpp - the height helper of the landscape smoothing of src\world (0x41F9A0). Names are guesses from use. */
#ifndef S4E_WORLD_HEIGHTSMOOTHING_HPP
#define S4E_WORLD_HEIGHTSMOOTHING_HPP

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace world {

class HeightSmoothing {
public:
    /* 0x41F9A0 (cdecl, seven arguments: cell, x, y, then four byte pointers; ret; no return value in eax). Only the
     * cells that carry a smoothing mark 1 or 2 (mask 3) count: the cell above-left and above (row y - 1) and the cell
     * below and below-right (row y + 1). The outputs start at highest 0 and lowest 0xE1. A row without a counted cell
     * gets the height of the cell itself; the row below is set to the cell's height when y + 1 is outside the map. */
    static void CC_CDECL NeighbourRangesOfMarked(int32_t cell, int32_t x, int32_t y, uint8_t *highestAbove,
                                                 uint8_t *lowestAbove, uint8_t *highestBelow, uint8_t *lowestBelow);
};

} // namespace world
} // namespace editor

#endif
