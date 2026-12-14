/* game/CEntityEvent.hpp - the event that the simulation posts to an entity (RTTI CEntityEvent, vtable 0x5C2524, 0x18 bytes).
   A guess for its fields from its uses (IFlyingEntity::UnloadPassengers, CCart::ReleaseGarrison): the type (0x19, 0x11, 9),
   a sub-type (0xD with 0x11), a value and the position (+0x10). The entity gets it through its vtable slot 20 (0x50). */
#ifndef S4R_CENTITYEVENT_HPP
#define S4R_CENTITYEVENT_HPP

#include "msvc6.h"

namespace game::simulation {

struct CEntityEvent {
    void *vtbl;   /* +0x00: the vtable 0x5C2524 (ENTITY_EVENT_VTBL) */
    int type;     /* +0x04 */
    int sub;      /* +0x08 */
    int value;    /* +0x0C */
    int pos;      /* +0x10: a position word (x in the low word, y in the high word) */
    int tail;     /* +0x14 */
};

static_assert(sizeof(CEntityEvent) == 0x18, "CEntityEvent is 0x18 bytes");

}

#endif
