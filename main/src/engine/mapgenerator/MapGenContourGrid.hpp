/*
 * MapGenContourGrid.hpp - engine::mapgenerator::MapGenContourGrid (MapGenerator.dll, no vtable): the MapGenGrid that the trace
 * pass 0x1A801DC0 works on. It is the object stored in MapGenGrid::Current() (0x1A809070) by InitRandomMap (0x1A8031A0), created
 * by its constructor 0x1A801D70 (which calls MapGenGrid::Allocate). The name and the field names are guesses from the listing.
 * Layout: +0 cells, +4 side (MapGenGrid); +8 Bound8, +0xC Bound12, +0x10 Bound16 (ints); +0x14 DirX[8]; +0x34 DirY[8].
 * The cells are read as bytes in two ways: plane 0 and plane 1 at (y*side+x)*2 and +1, and bytes at (2y+1)*side+2x and +1.
 */
#ifndef S4R_ENGINE_MAPGENERATOR_MAPGENCONTOURGRID_HPP
#define S4R_ENGINE_MAPGENERATOR_MAPGENCONTOURGRID_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "engine/mapgenerator/MapGenGrid.hpp"

namespace engine {
namespace mapgenerator {

class MapGenContourGrid : public MapGenGrid {
public:
    /* 0x1A801DC0 (thiscall, ret 0): the trace pass. It counts the cells of the field (0x1A80906C) with value 1 into the
     * two-byte planes, draws Bound8 random marks with FloodFindNearest, then Bound12 and Bound16 more, and marks the points
     * of the point list 0x1A809068 (GetFirst / SetFirst / SetThird) with the ring of DirX / DirY. See MapGenContourGrid.cpp. */
    void Trace();

    int32_t Bound8;        /* +0x08: the count of the first marks (0.15f * the scaled count) */
    int32_t Bound12;       /* +0x0C: the limit of the first flood marks (0.5f * count, plus half and quarter of the point count) */
    int32_t Bound16;       /* +0x10: the limit of the second flood marks (Bound8 with the same additions as Bound12) */
    int32_t DirX[8];       /* +0x14: the eight neighbour offsets (x), in ring order */
    int32_t DirY[8];       /* +0x34: the eight neighbour offsets (y), in ring order */
};

static_assert(offsetof(MapGenContourGrid, Bound8) == 0x08, "MapGenContourGrid::Bound8");
static_assert(offsetof(MapGenContourGrid, Bound12) == 0x0C, "MapGenContourGrid::Bound12");
static_assert(offsetof(MapGenContourGrid, Bound16) == 0x10, "MapGenContourGrid::Bound16");
static_assert(offsetof(MapGenContourGrid, DirX) == 0x14, "MapGenContourGrid::DirX");
static_assert(offsetof(MapGenContourGrid, DirY) == 0x34, "MapGenContourGrid::DirY");
static_assert(sizeof(MapGenContourGrid) == 0x54, "MapGenContourGrid size");

} /* namespace mapgenerator */
} /* namespace engine */

namespace engine {
namespace mapgenerator {
/* hook thunk (the replacement installed at 0x1A801DC0) */
void CC_THISCALL MapGenHook_MapGenContourGrid_Trace(MapGenContourGrid *self);
} /* namespace mapgenerator */
} /* namespace engine */

#endif
