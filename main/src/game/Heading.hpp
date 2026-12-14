/* game/Heading.hpp - Heading, a direction on the hex map */
#ifndef S4R_GAME_HEADING_HPP
#define S4R_GAME_HEADING_HPP

#include "msvc6.h"

namespace game {

/* The direction an entity faces: one of the six neighbours of a cell, named by the step to it in map coordinates.
   util::HexSector (0x51BAC0) and util::HexDirection (0x51BBE0) give these numbers for those steps. The original has no
   name for the type. The byte is signed where the original sign-extends it (static_cast<int8_t> there). */
enum class Heading : uint8_t {
    PlusX        = 0,   /* (+1,  0) */
    PlusXPlusY   = 1,   /* (+1, +1) */
    PlusY        = 2,   /* ( 0, +1) */
    MinusX       = 3,   /* (-1,  0) */
    MinusXMinusY = 4,   /* (-1, -1) */
    MinusY       = 5,   /* ( 0, -1) */
};
static_assert(sizeof(Heading) == 1, "the heading is one byte");

}

#endif
