/* game/MapCell.hpp - one cell of the map: the 4-byte record of the cell array at the pointer 0x6829A0 (one record per cell,
   the cell index is the record's index, see MapPosition.hpp for the index).
   Fields, as far as the code shows:
     +0  height: the low byte is the cell's height (CGameRun, CStatistic read the dword's low byte)
     +1  level: the byte the ship code compares with 8 (ShipCoast, ShipMark, ShipCoastMap). The AI reads the same byte as a
         kind and tests it for 0x20, rock (see game/ai/AICellKinds.hpp, MapCellIsRock). CLogic and CStateGame_Render call it
         the ground type, and CLandAnimal reads its high nibble (0xF0) as a type. The readers differ, so the field is named by
         the ship code's use and the others still read the byte directly.
     +2  word2: not known; no reader found yet.
   The array is read through the pointer each time (the original's pointer can be replaced when a map is loaded). */
#ifndef S4R_GAME_MAPCELL_HPP
#define S4R_GAME_MAPCELL_HPP

#include "msvc6.h"
#include "game/MapPosition.hpp"

namespace game {

struct MapCell {
    uint8_t height; /* +0: the low byte of the cell's dword */
    uint8_t level;  /* +1: the level byte (see the header comment) */
    uint16_t word2; /* +2: not known */
};

static_assert(sizeof(MapCell) == 4, "a map cell is four bytes");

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
    MapCell &At(CellIndex cell) const
    {
        return Cells()[static_cast<uint32_t>(cell)];
    }

    /* the index of the CELL a position lies in: the cell coordinates (fine >> 4), row-major with the map width */
    CellIndex Cell(MapPosition p) const
    {
        return GridIndex(static_cast<uint32_t>(p.CellX()), static_cast<uint32_t>(p.CellY()), static_cast<uint32_t>(Size()));
    }

    /* the index on the FINE grid of a position: the fine coordinates with no shift, row-major with the map width. This is what
       the walker and the role code compute as y * width + x on the fine values. */
    CellIndex Fine(MapPosition p) const
    {
        return GridIndex(static_cast<uint32_t>(p.FineX()), static_cast<uint32_t>(p.FineY()), static_cast<uint32_t>(Size()));
    }
};

} /* namespace game */

#endif
