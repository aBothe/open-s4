/* game/objects/CartGoodsSlot.hpp - CartGoodsSlot */
#ifndef S4R_GAME_OBJECTS_CARTGOODSSLOT_HPP
#define S4R_GAME_OBJECTS_CARTGOODSSLOT_HPP

#include <stdint.h>

namespace game::simulation {

/* one goods slot of the cart (0xC bytes; six of them from +0xE0). kind is the goods kind (0 = empty), count the goods in the slot
   (at most eight). The third word is not read by the functions that use the slots (its use is not known). */
struct CartGoodsSlot {
    int32_t kind;    /* +0x00 */
    int32_t count;   /* +0x04 */
    int32_t spare;   /* +0x08 */
};
static_assert(sizeof(CartGoodsSlot) == 0xC, "a cart goods slot is 0xC bytes");

} /* namespace game::simulation */

#endif
