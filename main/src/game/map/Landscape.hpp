/* game/map/Landscape.hpp - the map's per-cell tables: the cell array (MapCell.hpp) and the word tables beside it, read through
   their pointer globals each time (the original's pointers can be replaced when a map is loaded). */
#ifndef S4R_GAME_LANDSCAPE_HPP
#define S4R_GAME_LANDSCAPE_HPP

#include "game/map/TileRecord.hpp"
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

    /* the terrain kind of a cell */
    CellKind KindAt(uint32_t cell) const
    {
        return Cells()[cell].kind;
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

    /* a word per cell at the pointer 0x68299C: the catapult path classes pass a cell whose word minus one is below 0xBFFF, and
       CHJBRole::FindKeyCell prefers a cell with a nonzero word. The name is a guess. */
    uint16_t *PassWords() const
    {
        return *reinterpret_cast<uint16_t *const *>(0x0068299C);
    }

    /* the cell flags: a pointer at 0x681CF0 to one byte per cell (the cell index is y * Size() + x; bit 0 blocked, bit 2 and
       bit 4 are used by the AI and the animals; the readers name the bits) */
    uint8_t *CellFlags() const
    {
        return *reinterpret_cast<uint8_t *const *>(0x00681CF0);
    }

    /* the tile of a cell: a pointer at 0x681DFC to one word per cell, the index of the cell's TileRecord */
    uint16_t *TileIds() const
    {
        return *reinterpret_cast<uint16_t *const *>(0x00681DFC);
    }

    /* the level byte of a cell: a pointer at 0x681E0C to one byte per cell (low nibble: the level; high nibble set: fixed) */
    uint8_t *LevelBytes() const
    {
        return *reinterpret_cast<uint8_t *const *>(0x00681E0C);
    }

    /* a second flag byte per cell: a pointer at 0x681E04 (the path search and the settlers' steps read it; 0x7 marks a
       cell that holds a pile). The name is a guess: the bits are not all known. */
    uint8_t *StepFlags() const
    {
        return *reinterpret_cast<uint8_t *const *>(0x00681E04);
    }

    /* the ship word of a cell: a pointer at 0xA094C8 to one word per cell (bits 8 to 15 mark coast and ship state, the low
       byte is the step cost). A reference, because CShipRegistry sets and clears the pointer. */
    uint16_t *&ShipWords() const
    {
        return *reinterpret_cast<uint16_t **>(0x00A094C8);
    }

    /* the territory of a cell: a pointer at 0x9A4124 to one word per cell, an index into the territory records */
    uint16_t *TerritoryIndex() const
    {
        return *reinterpret_cast<uint16_t *const *>(0x009A4124);
    }

    /* the player slot that owns a cell's territory, from the cell's TileRecord */
    unsigned OwnerSlot(unsigned cell) const
    {
        return ::game::map::TileRecord::At(TerritoryIndex()[cell]).OwningPlayer();
    }

    /* the index of the cell at a position: y * the map width + x (the position is in whole cells). This is what the walker and the
       role code compute as y * width + x. */
    map::CellIndex Index(map::MapPosition p) const
    {
        return map::GridIndex(static_cast<uint32_t>(p.X()), static_cast<uint32_t>(p.Y()), static_cast<uint32_t>(Size()));
    }

    /* 0x4019E0 (cdecl, one argument: the cell index; ret 0): the ground of a cell changes over time. The cell's kind byte (byte +1
       of its record) must have the high nibble 0x10. The step byte of the cell (StepFlags) counts up in its high five bits; at
       0x50 under the mask 0xF8 it becomes (byte & 0xF9) | 1 and, when the graphics engine's CanChangeGround (column, row, 0x1C) allows it, the kind becomes 0x1C
       and UpdateWorldPosition runs. Then, when the step byte masked with 0xF8 is 0x78, the same with 0x1D. The name is a guess.
       The file is Landscape.cpp. */
    static void UpdateCellGround(int32_t cell);

    /* 0x401AD0 (cdecl, one argument: the cell index; ret 0): the sibling of UpdateCellGround. The step byte's high five bits count
       down (wrapping), and the kinds 0x1C (for the masked byte 0x50) and 0x10 (for 0x30) are set when CanChangeGround allows it.
       The name is a guess. The file is Landscape.cpp. */
    static void UpdateCellGroundDown(int32_t cell);

    /* 0x437B10 (cdecl, one argument: the cell index; ret 0; ecx is not used): the largest of three height differences around the
       cell, each the absolute difference of the heights (MapCell::height) of two cells: the west and east neighbours, the cells one
       row above and below (Size() is the row stride), and the diagonal pair one step beyond those. The result is an int. */
    static int32_t MaxSlopeAt(int32_t cell);
};

} /* namespace game::map */

/* the hook entry of Landscape::UpdateCellGround (0x4019E0, cdecl, one argument; ret 0) */
void CC_CDECL S4R_Landscape_UpdateCellGround(int32_t cell);
/* the hook entry of Landscape::UpdateCellGroundDown (0x401AD0, cdecl, one argument; ret 0) */
void CC_CDECL S4R_Landscape_UpdateCellGroundDown(int32_t cell);
/* the hook entry of Landscape::MaxSlopeAt (0x437B10, cdecl, one argument; ret 0) */
int32_t CC_CDECL S4R_Landscape_MaxSlopeAt(int32_t cell);

#endif
