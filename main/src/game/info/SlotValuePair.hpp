/* game/info/SlotValuePair.hpp - SlotValuePair: the two bytes an info record keeps of one listed object (the info panel pairs). */
#ifndef S4R_GAME_INFO_SLOTVALUEPAIR_HPP
#define S4R_GAME_INFO_SLOTVALUEPAIR_HPP

#include <stdint.h>

namespace game::info {

struct SlotValuePair {
    uint8_t slot15;   /* +0: the value of the object's slot 15 */
    uint8_t slot10;   /* +1: the value of the object's slot 10 (its health) */
};
static_assert(sizeof(SlotValuePair) == 2, "SlotValuePair is two bytes");

} /* namespace game::info */

#endif
