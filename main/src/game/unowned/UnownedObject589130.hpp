/* game/unowned/UnownedObject589130.hpp - the object of 0x589130: its class is not known, only the fields that code reaches */
#ifndef S4R_UNOWNEDOBJECT589130_HPP
#define S4R_UNOWNEDOBJECT589130_HPP

#include "msvc6.h"

namespace game::unowned {

struct UnownedObject589130 {
    struct Target {
        uint8_t  unknown00[0x0C];
        uint32_t flags; /* +0x0C */
    };

    uint8_t unknown00[0x2C];
    Target *target; /* +0x2C */
};
static_assert(offsetof(UnownedObject589130, target) == 0x2C, "target");

}

#endif
