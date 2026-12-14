/* game/EntityTaskNode.hpp - EntityTaskNode */
#ifndef S4R_GAME_ENTITYTASKNODE_HPP
#define S4R_GAME_ENTITYTASKNODE_HPP

#include "msvc6.h"
#include "game/CEntityTask.hpp"

namespace game::simulation {

struct EntityTaskNode {
    EntityTaskNode *next;   /* +0x00 */
    EntityTaskNode *prev;   /* +0x04 */
    CEntityTask record;     /* +0x08 */
};
static_assert(sizeof(EntityTaskNode) == 0x20, "EntityTaskNode is 0x20 bytes");

} /* namespace game::simulation */

#endif
