/* MapObjectCells.hpp - the passes over the whole map that rebuild what the map objects leave in the cell grids (0x4131A0,
 * 0x413260). The class of the original is not known (guess: the owner of the add function 0x413460); it has no field that
 * these functions read, so the object is only passed on. */
#ifndef EDITOR_TOOLS_MAPOBJECTCELLS_HPP
#define EDITOR_TOOLS_MAPOBJECTCELLS_HPP

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace tools {

class MapObjectCells {
public:
    /* 0x4131A0 (thiscall, no arguments; ret): clears the blocked bit of cells that nothing keeps blocked, then takes every
     * map object out of the cell info grid and adds it again through 0x413460. */
    void ReaddObjects();

    /* 0x413260 (no this; ret): writes the cell word of every cell with an object and sets flag 2 of the cells that the
     * object's kind covers. */
    static void CC_CDECL StampObjectCells();
};

void CC_THISCALL S4R_MapObjectCells_ReaddObjects(MapObjectCells *self); /* 0x4131A0 */

} // namespace tools
} // namespace editor

#endif
