/* game/info/TypeValuePair.hpp - TypeValuePair: one garrison entry of CMilitaryBuildingInfo: the settler type and its health in
   percent (0xFE: a free place, 0xFF: a place the building does not have; the value is 0 for both). */
#ifndef S4R_GAME_INFO_TYPEVALUEPAIR_HPP
#define S4R_GAME_INFO_TYPEVALUEPAIR_HPP

#include <stdint.h>

namespace game::info {

struct TypeValuePair {
    uint8_t type;    /* +0 */
    uint8_t value;   /* +1 */
};
static_assert(sizeof(TypeValuePair) == 2, "TypeValuePair is two bytes");

} /* namespace game::info */

#endif
