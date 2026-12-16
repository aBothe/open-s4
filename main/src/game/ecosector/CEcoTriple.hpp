/* game/ecosector/CEcoTriple.hpp - CEcoTriple: a 12-byte element of a vector that the insert 0x4FCD20 fills (three dwords,
   copied as they are; no constructor or destructor). The name is provisional: the owner of the vector is not identified,
   and its callers are the unported CEcoManager slots 45 and 46. Namespace game::ecosector. */
#ifndef S4R_CECOTRIPLE_HPP
#define S4R_CECOTRIPLE_HPP

#include "msvc6.h"

namespace game::ecosector {

struct CEcoTriple {
    uint32_t word0; /* +0x00: not known */
    uint32_t word4; /* +0x04: not known */
    uint32_t word8; /* +0x08: not known */
};

static_assert(sizeof(CEcoTriple) == 0xC, "CEcoTriple size");

} /* namespace game::ecosector */

#endif
