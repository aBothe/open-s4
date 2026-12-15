/* game/map/Landscape.hpp - the map's per-cell tables: the cell array (MapCell.hpp) and the word tables beside it, read through
   their pointer globals each time (the original's pointers can be replaced when a map is loaded). */
#ifndef S4R_GAME_LANDSCAPE_HPP
#define S4R_GAME_LANDSCAPE_HPP

#include "msvc6.h"
#include "game/map/MapCell.hpp"
#include "game/map/MapPosition.hpp"
#include "game/map/CellIndex.hpp"

namespace game::map {

/* The landscape: the cell array at the pointer 0x6829A0. One static instance (Landscape::Get()); it holds no state of its own,
   because the array pointer is read from its global on every call (the original replaces the pointer when a map loads).
   Every access to the array goes through here, so the address is named in one place. The byte and dword views are the same
   memory as the records. */
class Landscape {
public:
    /* the landscape: a view with no data members, so Get() is free; each accessor reads the globals when it is called */
    static Landscape Get()
    {
        return Landscape();
    }

    /* the map size in cells: the map is square, so this is both the width (the row stride) and the height (the global at
       0x6829A8, read on every call) */
    int Size() const
    {
        return *reinterpret_cast<const int *>(0x006829A8);
    }

    /* the array of records */
    MapCell *Cells() const
    {
        return *reinterpret_cast<MapCell *const *>(0x006829A0);
    }

    /* the same array as bytes (record * 4 + byte) and as dwords (one per cell) */
    uint8_t *Bytes() const
    {
        return reinterpret_cast<uint8_t *>(Cells());
    }

    uint32_t *Dwords() const
    {
        return reinterpret_cast<uint32_t *>(Cells());
    }

    /* the record of a cell */
    MapCell &At(map::CellIndex cell) const
    {
        return Cells()[static_cast<uint32_t>(cell)];
    }

    /* the object store: a pointer at 0x6829A4 to one word per cell, the id of the object on the cell (the index of the object
       table). Used by the minimap callback and by the cell queries (MapCells.cpp, CDecoObject). */
    uint16_t *ObjectStore() const
    {
        return *reinterpret_cast<uint16_t *const *>(0x006829A4);
    }

    /* the cell words: a pointer at 0x681E08 to one word per cell. Read as the object id of a cell by the render and the
       object code, and as a cost or flag word by the walkers and the pathfinder (the same table has both uses). */
    uint16_t *CellWords() const
    {
        return *reinterpret_cast<uint16_t *const *>(0x00681E08);
    }

    /* the cell flags: a pointer at 0x681CF0 to one byte per cell (the cell index is y * Size() + x; bit 0 blocked, bit 2 and
       bit 4 are used by the AI and the animals; the readers name the bits) */
    uint8_t *CellFlags() const
    {
        return *reinterpret_cast<uint8_t *const *>(0x00681CF0);
    }

    /* the territory of a cell: a pointer at 0x9A4124 to one word per cell, an index into the territory records */
    uint16_t *TerritoryIndex() const
    {
        return *reinterpret_cast<uint16_t *const *>(0x009A4124);
    }

    /* the player slot that owns a cell's territory: the low nibble of the first dword of its 0x14-byte record (table at 0x9040F8) */
    unsigned OwnerSlot(unsigned cell) const
    {
        const uint8_t *territories = reinterpret_cast<const uint8_t *>(0x009040F8);
        return *reinterpret_cast<const uint32_t *>(territories + TerritoryIndex()[cell] * 0x14) & 0xF;
    }

    /* the index of the CELL a position lies in: the cell coordinates (fine >> 4), row-major with the map width */
    map::CellIndex Cell(map::MapPosition p) const
    {
        return map::GridIndex(static_cast<uint32_t>(p.CellX()), static_cast<uint32_t>(p.CellY()), static_cast<uint32_t>(Size()));
    }

    /* the index on the FINE grid of a position: the fine coordinates with no shift, row-major with the map width. This is what
       the walker and the role code compute as y * width + x on the fine values. */
    map::CellIndex Fine(map::MapPosition p) const
    {
        return map::GridIndex(static_cast<uint32_t>(p.FineX()), static_cast<uint32_t>(p.FineY()), static_cast<uint32_t>(Size()));
    }
};

} /* namespace game::map */

#endif
