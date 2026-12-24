/*
 * MapGenCellMap.hpp - the cell array of MapGenerator.dll: four bytes per cell, row-major with the side of the grid
 * (index = y * side + x). Byte +0 is a value that the generator raises by 5, byte +1 is a kind (0x10 and 7 are the kinds
 * that Bump() handles). The DLL global at 0x1A80905C holds the pointer to the cell array.
 */
#ifndef S4R_ENGINE_MAPGENERATOR_MAPGENCELLMAP_HPP
#define S4R_ENGINE_MAPGENERATOR_MAPGENCELLMAP_HPP

#include <stddef.h>
#include <stdint.h>
#include "engine/CellKind.hpp"
#include "msvc6.h"

namespace engine {
namespace mapgenerator {

class MapGenCellMap {
public:
    struct Cell {
        uint8_t Value; /* +0 */
        engine::CellKind Kind;  /* +1 */
        uint8_t Pad[2];
    };

    /* the cell array the DLL global at 0x1A80905C points to (read on every call, never copied) */
    static Cell *Cells();
};

static_assert(sizeof(MapGenCellMap::Cell) == 4, "MapGenCellMap::Cell size");
static_assert(offsetof(MapGenCellMap::Cell, Kind) == 1, "MapGenCellMap::Cell::Kind");

} /* namespace mapgenerator */
} /* namespace engine */

#endif
