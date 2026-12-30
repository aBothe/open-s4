/* game/unowned/UnownedObject503E20.hpp - the object of 0x503E20: its class is not known, only the fields that code reaches */
#ifndef S4R_UNOWNEDOBJECT503E20_HPP
#define S4R_UNOWNEDOBJECT503E20_HPP

#include "msvc6.h"

namespace game::unowned {

struct UnownedObject503E20 {
    uint8_t  unknown00[0x38];
    uint32_t flags;  /* +0x38 */
    uint32_t first;  /* +0x3C */
    uint32_t second; /* +0x40 */
};
static_assert(offsetof(UnownedObject503E20, flags) == 0x38, "flags");
static_assert(offsetof(UnownedObject503E20, second) == 0x40, "second");

}

#endif
