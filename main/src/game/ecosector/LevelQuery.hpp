/* game/ecosector/LevelQuery.hpp - the query of CEcoManager's slot 66 */
#ifndef S4R_LEVELQUERY_HPP
#define S4R_LEVELQUERY_HPP

#include <stdint.h>

namespace game::ecosector {

struct LevelQuery {
    int32_t x;
    int32_t y;
    uint32_t unused08;
    uint32_t level;
};
static_assert(sizeof(LevelQuery) == 0x10, "a level query is 16 bytes");

} /* namespace game::ecosector */

#endif
