/* MapObjectCells.hpp - the passes over the whole map that rebuild what the map objects leave in the cell grids (0x4131A0,
 * 0x413260) and adding and removing one object. The class of the original is not known (guess: a list of the map objects
 * with the layout of ToolEntryList8 up to +0x10: vtable, count, capacity, a changed flag). */
#pragma once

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

    /* 0x413460 (thiscall: x, y, object id, test only; ret 0x10; returns 1 or 0): puts the object on the map when the
     * ground and the cells around it allow it */
    int32_t AddObject(int32_t x, int32_t y, int32_t objectId, int32_t testOnly);

    /* 0x413EF0 (thiscall: x, y, flag; ret 0xC): replaces or removes the object; returns 1 only for a replacement */
    int32_t RemoveObject(int32_t x, int32_t y, int32_t flag);

    /* 0x4140C0 (thiscall: x, y; ret 8; returns 1 or 0): removes the object of the cell */
    int32_t RemoveObjectAt(int32_t x, int32_t y);

    uint32_t objectHeader;  /* +0: the vptr word of the ToolEntryList8 object this view is laid over; not used here */
    int32_t count;          /* +4 */
    int32_t capacity;       /* +8 */
    uint32_t unknownC;      /* +0xC */
};

void CC_THISCALL S4R_MapObjectCells_ReaddObjects(MapObjectCells *self); /* 0x4131A0 */
int32_t CC_THISCALL S4R_MapObjectCells_AddObject(MapObjectCells *self, int32_t x, int32_t y, int32_t objectId,
                                                 int32_t testOnly); /* 0x413460 */
int32_t CC_THISCALL S4R_MapObjectCells_RemoveObjectAt(MapObjectCells *self, int32_t x, int32_t y); /* 0x4140C0 */
int32_t CC_THISCALL S4R_MapObjectCells_RemoveObject(MapObjectCells *self, int32_t x, int32_t y,
                                                    int32_t flag); /* 0x413EF0 */

} // namespace tools
} // namespace editor
