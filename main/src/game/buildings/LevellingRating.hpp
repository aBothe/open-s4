/* game/buildings/LevellingRating.hpp - the result of the site search of a building (CBuildingLists::FindSite427610): how
 * much the ground has to be levelled. */
#ifndef S4R_GAME_BUILDINGS_LEVELLINGRATING_HPP
#define S4R_GAME_BUILDINGS_LEVELLINGRATING_HPP

#include <stdint.h>

namespace game::buildings {

/* One byte, as CEcoSiteCandidate keeps it. The values 2..7 lie between Least and Most. A negative value means that the
 * site cannot be built on; -1 is the usual one, the test of the third race (0x427E30) also gives others. */
enum class LevellingRating : int8_t {
    Blocked = -1,
    None = 0,  /* no site or placement possible */
    Least = 1, /* also the only rating of a mine */
    Most = 8,
};

} // namespace game::buildings

#endif
