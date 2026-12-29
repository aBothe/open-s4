/* game/objects/PileRoleType.hpp - PileRoleType */
#ifndef S4R_GAME_OBJECTS_PILEROLETYPE_HPP
#define S4R_GAME_OBJECTS_PILEROLETYPE_HPP

#include <stdint.h>

namespace game::simulation {

/* The role type of a pile: the byte at +0x48 (CPile::roleType), set by the attach of the pile role and the argument of the
   pile role factories (PileRoleFactory.hpp). Production and deliver piles hold one kind of good. */
enum class PileRoleType : uint8_t {
    Production   = 0,
    Deliver      = 1,
    Storage      = 2,
    AnyWhere     = 3,
    Trade        = 4,
    BuildingSite = 5,
};

} /* namespace game::simulation */

#endif
