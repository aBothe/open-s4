/* LandscapeHeightSmoothing.hpp - 0x41F200: the height pass of the landscape smoothing of src\world. It walks the rings around
 * (x, y) and evens out the heights of the marked cells (the names are guesses from the use of the functions it calls). */
#ifndef S4E_WORLD_LANDSCAPEHEIGHTSMOOTHING_HPP
#define S4E_WORLD_LANDSCAPEHEIGHTSMOOTHING_HPP

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace world {

class LandscapeHeightSmoothing {
public:
    /* 0x41F200 (cdecl, two arguments: x, y; ret; returns eax = 1 or 0). Rings grow from the centre while a ring holds a
     * cell that changes or a cell with a mark 2, 4 or 8. Heights of marked cells are lowered to 0 or raised to 1 and kept
     * within the neighbour ranges of HeightSmoothing and MapTerrain. Returns 0, with the stroke taken back (ReleaseBuffer),
     * when a cell cannot be changed inside its ranges; 1 when the pass ends with nothing left to do. */
    static int32_t CC_CDECL Smooth(int32_t x, int32_t y);
};

} // namespace world
} // namespace editor

#endif
