/* game/unowned/UnownedObject5057E0.hpp - the object of 0x5057E0: its class is not known, only the fields that code reaches */
#ifndef S4R_UNOWNEDOBJECT5057E0_HPP
#define S4R_UNOWNEDOBJECT5057E0_HPP

#include "msvc6.h"

namespace game::unowned {

struct UnownedObject5057E0 {
    typedef uint32_t(CC_THISCALL *Handler)(void *subObject, uint32_t a, uint32_t b);

    uint8_t  unknown00[0x24];
    uint32_t offset24;      /* +0x24: added to base34 */
    uint8_t  unknown28[0x30 - 0x28];
    Handler  handler;       /* +0x30 */
    uint32_t base34;        /* +0x34 */
};
static_assert(offsetof(UnownedObject5057E0, offset24) == 0x24, "offset24");
static_assert(offsetof(UnownedObject5057E0, handler) == 0x30, "handler");
static_assert(offsetof(UnownedObject5057E0, base34) == 0x34, "base34");

}

#endif
