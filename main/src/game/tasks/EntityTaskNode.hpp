/* game/tasks/EntityTaskNode.hpp - EntityTaskNode */
#pragma once

#include "game/tasks/CEntityTask.hpp"

namespace game::tasks {

struct EntityTaskNode {
    EntityTaskNode *next;   /* +0x00 */
    EntityTaskNode *prev;   /* +0x04 */
    CEntityTask record;     /* +0x08 */
};
static_assert(sizeof(EntityTaskNode) == 0x20, "EntityTaskNode is 0x20 bytes");

} /* namespace game::tasks */
