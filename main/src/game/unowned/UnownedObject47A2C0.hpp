/* game/unowned/UnownedObject47A2C0.hpp - the object of 0x47A2C0: its class is not known, only the fields that code reaches */
#ifndef S4R_UNOWNEDOBJECT47A2C0_HPP
#define S4R_UNOWNEDOBJECT47A2C0_HPP

#include "game/unnamed/WordKeyListNode.hpp"
#include "msvc6.h"

namespace game::unowned {

struct UnownedObject47A2C0 {
    uint32_t unknown00;
    game::unnamed::WordKeyListNode *sentinel; /* +0x04 */
};
static_assert(offsetof(UnownedObject47A2C0, sentinel) == 0x4, "sentinel");

}

#endif
