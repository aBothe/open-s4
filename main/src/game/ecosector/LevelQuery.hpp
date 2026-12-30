/* game/ecosector/LevelQuery.hpp - the query of CEcoManager's slots 7 and 66 */
#ifndef S4R_LEVELQUERY_HPP
#define S4R_LEVELQUERY_HPP

#include <stdint.h>

namespace game::ecosector {

struct LevelQuery {
    int32_t x;
    int32_t y;
    uint32_t skipCentre; /* +0x08: slot 7 leaves out the centre cell when set; slot 66 does not read it */
    uint32_t level;
};
static_assert(sizeof(LevelQuery) == 0x10, "a level query is 16 bytes");

} /* namespace game::ecosector */

#endif
