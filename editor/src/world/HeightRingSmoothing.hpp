/* HeightRingSmoothing.hpp - the height smoothing that the hill tool runs around its centre cell (0x420070). Static: the
 * grids are globals (WorldMapGlobals.hpp). The name of the class is a guess from what the function does. */
#ifndef S4E_WORLD_HEIGHTRINGSMOOTHING_HPP
#define S4E_WORLD_HEIGHTRINGSMOOTHING_HPP

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace world {

class HeightRingSmoothing {
public:
    /* 0x420070 (cdecl, two arguments: the centre x, y; ret; returns 1 in eax on every path, no caller here reads it).
     * Walks the rings of cells around the centre, growing from ring 1, and moves the height of each unmarked cell into
     * the range of its marked neighbours. The walk stops at a ring that changed nothing, at a cell that the hill tool
     * must not touch, or at the ring that the brush size allows. */
    static int32_t CC_CDECL Smooth(int32_t centreX, int32_t centreY);
};

} // namespace world
} // namespace editor

#endif
