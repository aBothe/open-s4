/* game/map/CellKind.hpp - CellKind */
#ifndef S4R_GAME_CELLKIND_HPP
#define S4R_GAME_CELLKIND_HPP

#include "msvc6.h"

namespace game::map {

/* The terrain kind of a cell: the byte at +1 of its record. Kinds 1 to 8 are the eight water levels of the map editor. Rock
   (0x20) is the geologists' target (MapCellIsRock, 0x508180); its name is from that use and the rock next to the towers,
   not yet checked against the rendered tile. The KindXX values occur on the game's maps (counted on 20 of them) and are
   not named yet; other values may exist. */
enum class CellKind : uint8_t {
    Kind00 = 0x00,
    WaterLevel1 = 1,
    WaterLevel2 = 2,
    WaterLevel3 = 3,
    WaterLevel4 = 4,
    WaterLevel5 = 5,
    WaterLevel6 = 6,
    WaterLevel7 = 7,
    WaterLevel8 = 8,
    Kind10 = 0x10,
    Kind11 = 0x11,
    Kind12 = 0x12,
    Kind14 = 0x14,
    Kind15 = 0x15,
    Kind17 = 0x17,
    Kind18 = 0x18,
    Kind19 = 0x19,
    Kind1C = 0x1C,
    Kind1D = 0x1D,
    Rock = 0x20,
    Kind21 = 0x21,
    Kind23 = 0x23,
    Kind30 = 0x30,
    Kind40 = 0x40,
    Kind41 = 0x41,
    Kind50 = 0x50,
    Kind51 = 0x51,
    Kind60 = 0x60,
    Kind61 = 0x61,
    Kind62 = 0x62,
    Kind63 = 0x63,
    Kind80 = 0x80,
    Kind81 = 0x81,
    Kind90 = 0x90,
    Kind91 = 0x91,
};

/* the ship code's land test: kinds above the eighth water level are not water (the original compares the byte with 8 as an
   unsigned value, so kind 0 is not land) */
inline bool IsLandKind(CellKind kind)
{
    return static_cast<uint8_t>(kind) > static_cast<uint8_t>(CellKind::WaterLevel8);
}

} /* namespace game::map */

#endif
