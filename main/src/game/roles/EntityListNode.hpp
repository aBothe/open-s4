/* game/roles/EntityListNode.hpp - EntityListNode */
#ifndef S4R_GAME_ROLES_ENTITYLISTNODE_HPP
#define S4R_GAME_ROLES_ENTITYLISTNODE_HPP

#include "msvc6.h"

namespace game::roles {

/* a node of the entity lists of the loaders (the thief's list, the gardener's queue, the geologist's and the pioneer's list):
   the MSVC6 std::list node, _Next at +0 and _Prev at +4, the value (a CEntityTask copy, 0x18 bytes, S4R_CEntityTask_Copy) at +8;
   0x20 bytes in all (game_new(0x20)). The list head is a sentinel node of the same type (msvc6::InitListSentinel). */
struct EntityListNode {
    void   *next;
    void   *prev;
    uint8_t entry[0x18];
};
static_assert(sizeof(EntityListNode) == 0x20, "an entity list node is 0x20 bytes");

} /* namespace game::roles */

#endif
