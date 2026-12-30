/* game/unowned/UnownedObject404C80.hpp - the object of 0x404C80: its class is not known, only the fields that code reaches */
#ifndef S4R_UNOWNEDOBJECT404C80_HPP
#define S4R_UNOWNEDOBJECT404C80_HPP

#include "msvc6.h"

namespace game::unowned {

struct UnownedObject404C80 {
    uint8_t  unknown00[0x58];
    uint32_t field58; /* +0x58 */
};
static_assert(offsetof(UnownedObject404C80, field58) == 0x58, "field58");

}

#endif
