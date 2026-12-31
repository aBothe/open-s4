/* MapGrids.hpp - allocation, release and the passes over the grids of the loaded map. Static: the grids are globals
 * (WorldMapGlobals.hpp). The name of the class is a guess. */
#ifndef S4E_WORLD_MAPGRIDS_HPP
#define S4E_WORLD_MAPGRIDS_HPP

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace world {

class MapGrids {
public:
    /* 0x41B790 (cdecl, one argument: the map width; ret; returns 1 or 0): allocates the grids and objects of a map of
     * that width and hands them to the graphics engine. */
    static int32_t CC_CDECL Allocate(int32_t width);

    /* 0x41BAA0 (cdecl, no arguments; ret): takes the grids from the engine and frees them and the objects. The original
     * leaves whatever its last free returned in eax; no caller reads it, 0 here. */
    static int32_t CC_CDECL Release();

    /* 0x41D1F0 (cdecl, two arguments: width, the bits of MapFixup; ret; no caller reads eax). */
    static void CC_CDECL Fixup(int32_t width, uint32_t fixups);
};

} // namespace world
} // namespace editor

#endif
