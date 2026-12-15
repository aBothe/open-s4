/* game/map/CellKind.hpp - CellKind */
#ifndef S4R_GAME_CELLKIND_HPP
#define S4R_GAME_CELLKIND_HPP

#include "msvc6.h"

namespace game::map {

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

} /* namespace game::map */

#endif
