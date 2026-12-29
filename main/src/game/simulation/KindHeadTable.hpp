/* game/simulation/KindHeadTable.hpp - the word table at 0x732058 (guess: the name is from the use): the id of the first object of a
   list, one word per kind and player at index kind + 6 * player. The list walks (CKindHeadCursor, CPlayerKindCursor, NearestObject and
   others) start from it. A zero word is no object. */
#ifndef S4R_GAME_SIMULATION_KINDHEADTABLE_HPP
#define S4R_GAME_SIMULATION_KINDHEADTABLE_HPP

#include "game/simulation/OwnerTables.hpp"
#include <stdint.h>

namespace game::simulation {

struct KindHeadTable {
    /* the head id of the list of the kind of the player (index kind + 6 * player, a word at 0x732058) */
    static uint16_t Head(uint32_t kind, uint32_t player) { return reinterpret_cast<const uint16_t *>(game::simulation::OwnerTables::Instance().tables160)[kind + 6u * player]; }
};

}

#endif
