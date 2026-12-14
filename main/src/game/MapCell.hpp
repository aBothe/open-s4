/* game/MapCell.hpp - one cell of the map: the 4-byte record of the cell array at the pointer 0x6829A0 (one record per cell,
   the cell index is the record's index, see MapPosition.hpp for the index).
   Fields, as far as the code shows:
     +0  height: the low byte is the cell's height (CGameRun, CStatistic read the dword's low byte)
     +1  kind: the ground byte. The AI reads it as the kind (rock is 0x20, see game/ai/AICellKinds.hpp). Other subsystems
         read the same byte differently: CLogic and CStateGame_Render call it the ground type, CLandAnimal reads its high
         nibble (0xF0) as the type, and the ship code (ShipCoast, ShipMark) reads it as the level. The meaning is not settled,
         so it is named by its raw value here.
     +2  word2: not known; no reader found yet.
   The array is read through the pointer each time (the original's pointer can be replaced when a map is loaded). */
#ifndef S4R_GAME_MAPCELL_HPP
#define S4R_GAME_MAPCELL_HPP

#include "msvc6.h"
#include "game/MapPosition.hpp"

namespace game {

struct MapCell {
    uint8_t height; /* +0: the low byte of the cell's dword */
    uint8_t kind;   /* +1: the ground byte (see the header comment) */
    uint16_t word2; /* +2: not known */
};

static_assert(sizeof(MapCell) == 4, "a map cell is four bytes");

/* the first record of the cell array (the pointer at 0x6829A0) */
inline const MapCell *MapCells()
{
    return *reinterpret_cast<const MapCell *const *>(0x006829A0);
}

/* the record of a cell */
inline const MapCell &MapCellAt(CellIndex cell)
{
    return MapCells()[static_cast<uint32_t>(cell)];
}

} /* namespace game */

#endif
