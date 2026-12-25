/*
 * TerrainCells.hpp - GfxEngine's own view of the map cell array (set by 0x18C02050, which SetGfxLayerAccess calls): the
 * redraw marking, the slope shading and the ground type check on it. The class name is from the job of the functions.
 */
#ifndef S4R_ENGINE_GFXENGINE_TERRAINCELLS_HPP
#define S4R_ENGINE_GFXENGINE_TERRAINCELLS_HPP

#include <stddef.h>
#include "msvc6.h"

namespace engine::gfxengine {

class TerrainCells {
public:
    /* one map cell, 4 bytes */
    struct Cell {
        uint8_t height;     /* +0 (its difference across a cell gives the shade) */
        uint8_t groundType; /* +1 (checked against the neighbour table by CanChangeGroundType) */
        uint8_t shade;      /* +2 the low nibble is the slope shade; the high bits are other flags */
        uint8_t flags;      /* +3 bit 0x40: redraw (read by the delta draw) */
    };
    static const uint8_t kRedraw = 0x40;

    /* 0x18C02070 (cdecl(x, y, index, newType) -> al): marks the six neighbours of (x, y) that are on the map for redraw,
     * and returns whether newType may border the ground type of each of them (a neighbour off the map is accepted) */
    static bool CanChangeGroundType(int32_t x, int32_t y, int32_t index, int32_t newType);

    /* 0x18C02590 (cdecl(index, isNeighbour)): sets the cell's shade from the heights of the cells one row up and down
     * (the cell's own height at the map's edge) and marks it for redraw; unless isNeighbour, does the same for those two */
    static void UpdateShading(int32_t index, bool isNeighbour);

    /* 0x18C02240 (cdecl(type, neighbourType) -> al): true when the types are equal, neighbourType is -1 (no cell), or
     * neighbourType is in the list of type. The original keeps it as a function of its own (other callers). */
    static bool MayBorder(int32_t type, int32_t neighbourType);

    static int32_t &MapSize() { static int32_t value = {}; return value; }   /* cells per row */
    static Cell *&Cells() { static Cell *value = {}; return value; }
    static int32_t &CellCount() { static int32_t value = {}; return value; } /* map size squared */

private:
    /* one row of the table 0x18C3119C per ground type: the ground types it may border, ended by -1 */
    static const int32_t kNeighbourListLength = 16;
    static const int16_t *AllowedNeighbours(int32_t type)
    { return kAllowedNeighbours[type]; }
    static const int16_t kAllowedNeighbours[256][kNeighbourListLength]; /* GfxEngine.dll 0x18C3119C */

    /* marks the cell for redraw and returns its ground type */
    static int32_t MarkNeighbour(int32_t index);
};

static_assert(sizeof(TerrainCells::Cell) == 4, "TerrainCells::Cell");
static_assert(offsetof(TerrainCells::Cell, groundType) == 1, "TerrainCells::Cell::groundType");
static_assert(offsetof(TerrainCells::Cell, shade) == 2, "TerrainCells::Cell::shade");
static_assert(offsetof(TerrainCells::Cell, flags) == 3, "TerrainCells::Cell::flags");

/* hook entry of TerrainCells::MayBorder (0x18C02240, cdecl, returns al) */
bool CC_CDECL S4R_TerrainCells_MayBorder(int32_t type, int32_t neighbourType);

} /* namespace engine::gfxengine */

#endif
