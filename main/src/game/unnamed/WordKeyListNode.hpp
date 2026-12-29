/* game/unnamed/WordKeyListNode.hpp - a node of a circular list whose word key is at +8 (no class is known for the list; the name
 * describes the fields that 0x47A2C0 reads). The list sentinel is the node stored at this + 4 of the list owner. */
#ifndef S4R_GAME_UNNAMED_WORDKEYLISTNODE_HPP
#define S4R_GAME_UNNAMED_WORDKEYLISTNODE_HPP

#include <stdint.h>
#include <stddef.h>

namespace game::unnamed {

struct WordKeyListNode {
    WordKeyListNode *next;      /* +0x00 */
    uint8_t          unknown04[4]; /* +0x04 */
    uint16_t         key;       /* +0x08 */
};

static_assert(offsetof(WordKeyListNode, next) == 0x00, "WordKeyListNode::next");
static_assert(offsetof(WordKeyListNode, key) == 0x08, "WordKeyListNode::key");

} /* namespace game::unnamed */

#endif
