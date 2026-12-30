/* game/unowned/UnownedObject49B720.hpp - the object of 0x49B720: its class is not known, only the fields that code reaches */
#ifndef S4R_UNOWNEDOBJECT49B720_HPP
#define S4R_UNOWNEDOBJECT49B720_HPP

#include "msvc6.h"

namespace game::unowned {

struct UnownedObject49B720 {
    uint8_t  unknown00[0x10];
    uint16_t key;       /* +0x10 */
    uint8_t  byteValue; /* +0x12 */
};
static_assert(offsetof(UnownedObject49B720, key) == 0x10, "key");
static_assert(offsetof(UnownedObject49B720, byteValue) == 0x12, "byteValue");

}

#endif
