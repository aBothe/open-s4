/* game/unowned/UnownedObject443580.hpp - the object of 0x443580: its class is not known, only the fields that code reaches */
#ifndef S4R_UNOWNEDOBJECT443580_HPP
#define S4R_UNOWNEDOBJECT443580_HPP

#include "msvc6.h"

namespace game::unowned {

struct UnownedObject443580 {
    uint8_t   unknown000[0x188];
    uint16_t *begin; /* +0x188: a vector of object ids */
    uint16_t *end;   /* +0x18C */
};
static_assert(offsetof(UnownedObject443580, begin) == 0x188, "begin");
static_assert(offsetof(UnownedObject443580, end) == 0x18C, "end");

}

#endif
