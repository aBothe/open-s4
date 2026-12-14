/* game/MapCell.hpp - one cell of the map: the 4-byte record of the cell array at the pointer 0x6829A0 (one record per cell,
   the cell index is the record's index, see MapPosition.hpp for the index). The array itself is read through
   Landscape (Landscape.hpp).
   Fields, as far as the code shows:
     +0  height: the low byte is the cell's height (CGameRun, CStatistic read the dword's low byte)
     +1  kind: the terrain kind, see CellKind. The ship code (ShipCoast, ShipMark, ShipCoastMap) skips land kinds, so ships
         only mark water. The AI tests the kind for Rock (MapCellIsRock).
         CLogic and CStateGame_Render call it the ground type, and CLandAnimal reads its high nibble (0xF0) as a type.
     +2  word2: not known; no reader found yet. */
#ifndef S4R_GAME_MAPCELL_HPP
#define S4R_GAME_MAPCELL_HPP

#include "msvc6.h"
#include "game/CellKind.hpp"

namespace game {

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

} /* namespace game */

#endif
