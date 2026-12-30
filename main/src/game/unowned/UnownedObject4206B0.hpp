/* game/unowned/UnownedObject4206B0.hpp - the object of 0x4206B0: its class is not known, only the fields that code reaches */
#ifndef S4R_UNOWNEDOBJECT4206B0_HPP
#define S4R_UNOWNEDOBJECT4206B0_HPP

#include "msvc6_vector.h"
#include "msvc6.h"

namespace game::unowned {

struct UnownedObject4206B0 {
    uint8_t                unknown000[0x2C0];
    msvc6::Vector<uint8_t> vectors[9]; /* +0x2C0 */
};
static_assert(offsetof(UnownedObject4206B0, vectors) == 0x2C0, "vectors");

}

#endif
