/* game/TribeKind.hpp - the tribes of the game, by the kind number the tribe-based priority classes take (the low byte
   of the constructor's argument). DarkTribe is played only by the AI, so it has no building supply priority and no
   good transport table. */
#ifndef S4R_TRIBEKIND_HPP
#define S4R_TRIBEKIND_HPP

#include "msvc6.h"

namespace game::simulation {

enum class TribeKind : uint8_t {
    Romans = 0,
    Mayans = 1,
    Vikings = 2,
    DarkTribe = 3,   /* AI-only: no supply priority, no transport table */
    Trojans = 4,
};

}

#endif
