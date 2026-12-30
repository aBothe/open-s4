/* game/unowned/UnownedObject50C720.hpp - the object of 0x50C720: its class is not known, only the fields that code reaches */
#ifndef S4R_UNOWNEDOBJECT50C720_HPP
#define S4R_UNOWNEDOBJECT50C720_HPP

#include "msvc6.h"

namespace game::unowned {

struct UnownedObject50C720 {
    uint8_t  unknown00[0x0C];
    uint32_t row; /* +0x0C: the row of the cell word table */
};
static_assert(offsetof(UnownedObject50C720, row) == 0xC, "row");

}

#endif
