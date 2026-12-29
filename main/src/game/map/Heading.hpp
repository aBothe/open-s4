/* game/map/Heading.hpp - Heading, a direction on the hex map */
#ifndef S4R_GAME_HEADING_HPP
#define S4R_GAME_HEADING_HPP

#include <stdint.h>

namespace game::map {

/* The direction an entity faces: one of the six neighbours of a cell, named by where it lies on screen. The map is drawn
   sheared: a cell is at screen x = 24 * (x - y / 2), y = 12 * y (the camera code and GetClosestMapPoint agree), so there is
   no step straight north or south. game::map::HexSector (0x51BAC0) and game::map::HexDirection (0x51BBE0) give these numbers. The
   original has no name for the type. The byte is signed where the original sign-extends it (static_cast<int8_t> there). */
enum class Heading : uint8_t {
    East      = 0,   /* map step (+1,  0) */
    SouthEast = 1,   /* map step (+1, +1) */
    SouthWest = 2,   /* map step ( 0, +1) */
    West      = 3,   /* map step (-1,  0) */
    NorthWest = 4,   /* map step (-1, -1) */
    NorthEast = 5,   /* map step ( 0, -1) */
};
static_assert(sizeof(Heading) == 1, "the heading is one byte");

}

#endif
