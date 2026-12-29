/* game/SMessageVector.hpp - SMessageVector */
#ifndef S4R_GAME_SMESSAGEVECTOR_HPP
#define S4R_GAME_SMESSAGEVECTOR_HPP

#include "msvc6.h"
#include "msvc6_vector.h"
#include "game/SGameMessage.hpp"

namespace game {

/* A std::vector<SGameMessage *> (VC6 layout of msvc6::Vector: allocator byte, first, last, end) */
struct SMessageVector : msvc6::Vector<SGameMessage *> {
    static SMessageVector &Instance() { alignas(4) static uint8_t storage[0x10]{}; return reinterpret_cast<SMessageVector &>(storage); } /* 0x7D20D0 */
};

} /* namespace game */

#endif
