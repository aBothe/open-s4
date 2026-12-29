/* game/animals/RingNode.hpp - RingNode */
#ifndef S4R_GAME_ANIMALS_RINGNODE_HPP
#define S4R_GAME_ANIMALS_RINGNODE_HPP

#include <stdint.h>

namespace game::animals {

/* a node of the animal's ring list (0x20 bytes from the pool-less allocator; the first two dwords link it) */
struct RingNode {
    RingNode *next;   /* +0x00 */
    RingNode *prev;   /* +0x04 */
    uint8_t   pad[0x20 - 8];
};

} /* namespace game::animals */

#endif
