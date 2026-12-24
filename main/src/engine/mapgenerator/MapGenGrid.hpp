/*
 * MapGenGrid.hpp - a square grid of bytes used by MapGenerator.dll (side length and cell array, no vtable).
 */
#ifndef S4R_ENGINE_MAPGENERATOR_MAPGENGRID_HPP
#define S4R_ENGINE_MAPGENERATOR_MAPGENGRID_HPP

#include <stddef.h>
#include <stdint.h>

namespace engine {
namespace mapgenerator {

class MapGenGrid {
public:
    /* 0x1A802A40: thiscall, ret 4. Stores the side, allocates side*side bytes and zeroes them; returns this. */
    MapGenGrid *Allocate(int32_t sideLength);
    /* 0x1A802A80: thiscall, ret 0. Frees the cell array (the pointer itself is not cleared). */
    void Release();
    /* 0x1A802A90: thiscall, ret 8. Returns the cell at (x, y), or -1 when x or y is at or above the side. */
    int32_t CellAt(int32_t x, int32_t y) const;
    /* 0x1A802AC0: thiscall, ret 0xC. Stores value at (x, y) when x and y are below the side. */
    void SetCell(int32_t x, int32_t y, uint8_t value);
    /* 0x1A802AF0: thiscall, ret 4. Returns cell number index (row-major), or -1 when index >= side*side. */
    int32_t RawAt(int32_t index) const;
    /* 0x1A8027D0: thiscall, ret 0x10. Flood fill from (*x, *y) over the cells (8 neighbours, a 256-entry ring queue, a
     * visited buffer of side*side bytes from operator new). A neighbour is entered when it is unvisited and, if onlyNonZero,
     * its cell is not 0. Of the entered cells whose value equals value, the one nearest (Manhattan) to the start is written
     * to *x and *y, and true is returned. False (nothing written) when no such cell exists. */
    bool FloodFindNearest(int32_t *x, int32_t *y, int32_t value, uint8_t onlyNonZero);

    /* the grid the DLL's functions work on: global at 0x1A809070 (read and written through the reference, as the original does) */
    static MapGenGrid *&Current() { return *reinterpret_cast<MapGenGrid **>(static_cast<uintptr_t>(0x1A809070u)); }

    int32_t Side() const { return side; }

    /* data members (public so the layout asserts below can check them) */
    uint8_t *cells; /* +0x00 */
    int32_t side;   /* +0x04 */
};

static_assert(offsetof(MapGenGrid, cells) == 0x00, "MapGenGrid::cells");
static_assert(offsetof(MapGenGrid, side) == 0x04, "MapGenGrid::side");
static_assert(sizeof(MapGenGrid) == 0x08, "MapGenGrid size");

} /* namespace mapgenerator */
} /* namespace engine */

namespace engine {
namespace mapgenerator {
bool CC_THISCALL MapGenHook_MapGenGrid_FloodFindNearest(MapGenGrid *self, int32_t *x, int32_t *y, int32_t value, uint8_t onlyNonZero);
MapGenGrid *CC_THISCALL MapGenHook_MapGenGrid_Allocate(MapGenGrid *self, int32_t sideLength);
void CC_THISCALL MapGenHook_MapGenGrid_Release(MapGenGrid *self);
int32_t CC_THISCALL MapGenHook_MapGenGrid_CellAt(MapGenGrid *self, int32_t x, int32_t y);
void CC_THISCALL MapGenHook_MapGenGrid_SetCell(MapGenGrid *self, int32_t x, int32_t y, uint8_t value);
int32_t CC_THISCALL MapGenHook_MapGenGrid_RawAt(MapGenGrid *self, int32_t index);
} /* namespace mapgenerator */
} /* namespace engine */

#endif
