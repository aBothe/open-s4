/* game/info/KeyStatePair.hpp - KeyStatePair: one key of CStorageSideBarInfo: the key number and the storage's state for it. */
#ifndef S4R_GAME_INFO_KEYSTATEPAIR_HPP
#define S4R_GAME_INFO_KEYSTATEPAIR_HPP

#include <stdint.h>

namespace game::info {

struct KeyStatePair {
    uint8_t key;     /* +0 */
    uint8_t state;   /* +1 */
};
static_assert(sizeof(KeyStatePair) == 2, "KeyStatePair is two bytes");

} /* namespace game::info */

#endif
