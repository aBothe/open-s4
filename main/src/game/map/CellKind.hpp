/* game/map/CellKind.hpp - CellKind */
#ifndef S4R_GAME_CELLKIND_HPP
#define S4R_GAME_CELLKIND_HPP

#include "msvc6.h"

namespace game::map {

/* The terrain kind of a cell: the byte at +1 of its record. The names are rough, from how the software renderer draws a
   whole area of one kind (one screenshot each); only Rock also has a use in the code (the geologists' target,
   MapCellIsRock, 0x508180). Water0 is the lightest water and Water7 the darkest. Shore is drawn as Beach and was not seen on
   the 20 maps counted. River0..3 look like Water0 when a whole area has them. Other values may
   exist. */
enum class CellKind : uint8_t {
    Water0 = 0x00,
    Water1 = 0x01,
    Water2 = 0x02,
    Water3 = 0x03,
    Water4 = 0x04,
    Water5 = 0x05,
    Water6 = 0x06,
    Water7 = 0x07,
    Shore = 0x08,
    Grass = 0x10,
    GrassStony = 0x11,
    GrassLush = 0x12,
    GrassDry = 0x14,
    GrassDark = 0x15,
    GrassMuddy = 0x17,
    GrassPatchy = 0x18,
    GrassPlain = 0x19,
    Dirt = 0x1C,
    DirtStony = 0x1D,
    Rock = 0x20,
    RockDark = 0x21,
    RockLight = 0x23,
    Beach = 0x30,
    Desert = 0x40,
    DesertGrassy = 0x41,
    Swamp = 0x50,
    SwampGrassy = 0x51,
    River0 = 0x60,
    River1 = 0x61,
    River2 = 0x62,
    River3 = 0x63,
    Snow = 0x80,
    SnowRocky = 0x81,
    Mud = 0x90,
    MudDark = 0x91,
};

/* the ship code's land test: kinds above Shore (8) are land (the original compares the byte with 8 as an unsigned value) */
inline bool IsLandKind(CellKind kind)
{
    return static_cast<uint8_t>(kind) > static_cast<uint8_t>(CellKind::Shore);
}

/* the kinds come in groups of 16 (the high nibble): Water0, Grass, Rock, Beach, Desert, Swamp, River0, Snow and Mud are the
   first kinds of the groups. Whether kind is in the group of first */
inline bool IsInGroup(CellKind kind, CellKind first)
{
    return (static_cast<uint8_t>(kind) & 0xF0u) == (static_cast<uint8_t>(first) & 0xF0u);
}

} /* namespace game::map */

#endif
