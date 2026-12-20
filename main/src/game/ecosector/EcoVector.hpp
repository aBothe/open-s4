/* game/ecosector/EcoVector.hpp - EcoVector: the vector header of an eco sector's record lists (begin, end and storage end; the
   tag byte at +0 is the kind of the list, the record size is set by its user). The layout is the one the sector's constructor
   and destructor use (CEcoSector_Ctor.cpp, CEcoSector_Dtor.cpp). */
#ifndef S4R_GAME_ECOSECTOR_ECOVECTOR_HPP
#define S4R_GAME_ECOSECTOR_ECOVECTOR_HPP

#include "msvc6.h"

namespace game::ecosector {

struct EcoVector {
    uint8_t  tag;      /* +0: the kind byte (set by the constructor) */
    uint8_t  pad1[3];
    uint32_t begin;    /* +4 */
    uint32_t end;      /* +8 */
    uint32_t capacity; /* +0xC: the storage end */
};
static_assert(sizeof(EcoVector) == 0x10, "EcoVector is 0x10 bytes");

} /* namespace game::ecosector */

#endif
