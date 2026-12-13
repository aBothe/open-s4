/* game/EntityTask.hpp - the task record that the simulation posts to an entity (vtable 0x5C2524, RTTI CEntityEvent, 0x18 bytes).
   A guess for its fields from its uses (IFlyingEntity::UnloadPassengers, CCart::ReleaseGarrison): the type (0x19, 0x11, 9),
   a sub-type (0xD with 0x11), a value and the position (+0x10). The entity gets it through its vtable slot 20 (0x50). */
#ifndef S4R_ENTITYTASK_HPP
#define S4R_ENTITYTASK_HPP

#include "msvc6.h"

namespace game::simulation {

struct EntityTask {
    void *vtbl;   /* +0x00: the task vtable 0x5C2524 (ENTITY_EVENT_VTBL) */
    int type;     /* +0x04 */
    int sub;      /* +0x08 */
    int value;    /* +0x0C */
    int pos;      /* +0x10: a position word (x in the low word, y in the high word) */
    int tail;     /* +0x14 */
};

static_assert(sizeof(EntityTask) == 0x18, "EntityTask is 0x18 bytes");

}

#endif
