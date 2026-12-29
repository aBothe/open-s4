/* game/roles/buildings/DarkTempleTables.hpp - the lookup tables of the dark temple, filled once per process by the first
   constructed role (and again, without clearing, by a load): the exe's index table (0x72C2E4) and entry table (0x72C32C). */
#ifndef S4R_GAME_ROLES_BUILDINGS_DARKTEMPLETABLES_HPP
#define S4R_GAME_ROLES_BUILDINGS_DARKTEMPLETABLES_HPP

#include <stdint.h>

namespace game::roles::buildings {

struct DarkTempleTables {
    static inline uint8_t indexByKey[67] = {}; /* 0x72C2E4: the timer index of a key */
    static inline void *entries[6] = {};       /* 0x72C32C: the AI config object of each key */
};

}

#endif
