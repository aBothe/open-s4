/* game/MapCell.hpp - one cell of the map: the 4-byte record of the cell array at the pointer 0x6829A0 (one record per cell,
   the cell index is the record's index, see MapPosition.hpp for the index).
   Fields, as far as the code shows:
     +0  height: the low byte is the cell's height (CGameRun, CStatistic read the dword's low byte)
     +1  kind: the terrain kind, see CellKind. The ship code (ShipCoast, ShipMark, ShipCoastMap) skips land kinds, so ships
         only mark water. The AI tests the kind for Rock (MapCellIsRock).
         CLogic and CStateGame_Render call it the ground type, and CLandAnimal reads its high nibble (0xF0) as a type.
     +2  word2: not known; no reader found yet.
   The array is read through the pointer each time (the original's pointer can be replaced when a map is loaded). */
#ifndef S4R_GAME_MAPCELL_HPP
#define S4R_GAME_MAPCELL_HPP

#include "msvc6.h"
#include "game/MapPosition.hpp"

namespace game {

/* The terrain kind of a cell: the byte at +1 of its record. Kinds 1 to 8 are the eight water levels of the map editor; the
   other kinds are not all named yet (the names come from their use, and the others are to be found by sampling the map's kind
   bytes). Rock (0x20) is the geologists' target (MapCellIsRock, 0x508180); its name is from that use and the rock next to the
   towers, not yet checked against the rendered tile. */
enum class CellKind : uint8_t {
    WaterLevel1 = 1,
    WaterLevel2 = 2,
    WaterLevel3 = 3,
    WaterLevel4 = 4,
    WaterLevel5 = 5,
    WaterLevel6 = 6,
    WaterLevel7 = 7,
    WaterLevel8 = 8,
    Rock = 0x20,
};

/* the ship code's land test: kinds above the eighth water level are not water (the original compares the byte with 8 as an
   unsigned value, so kind 0 is not land) */
inline bool IsLandKind(CellKind kind)
{
    return static_cast<uint8_t>(kind) > static_cast<uint8_t>(CellKind::WaterLevel8);
}

struct MapCell {
    uint8_t height;  /* +0: the low byte of the cell's dword */
    CellKind kind;   /* +1: the terrain kind (see CellKind) */
    uint16_t word2;  /* +2: not known */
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
