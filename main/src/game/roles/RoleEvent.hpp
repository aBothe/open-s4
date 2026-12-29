/* game/roles/RoleEvent.hpp - the goal event that a settler role gets (the second argument of CHunterRole::HandleEvent,
   0x4502B0). Guess: no RTTI class of its own; only the fields the rebuilt role code reads are named. */
#ifndef S4R_ROLEEVENT_HPP
#define S4R_ROLEEVENT_HPP

#include <stdint.h>
#include <stddef.h>

namespace game {
namespace roles {

struct RoleEvent {
    uint8_t  pad0[4];
    uint32_t type;       /* +0x04: 1 = object goal, 5 = GATHER, 9 = release (see CHunterRole.hpp) */
    uint32_t subType;    /* +0x08: the sub-type of the event (the pioneer's 0x11 event needs 13) */
    uint32_t objectId;   /* +0x0C: index into CObjectList */
    uint32_t entity;     /* +0x10: the entity the gathering is for */
    uint32_t flags;      /* +0x14: bit 0x100 is set by the release (the original's `or bh, 1`) */
};

static_assert(offsetof(RoleEvent, type) == 0x04, "type");
static_assert(offsetof(RoleEvent, objectId) == 0x0C, "objectId");
static_assert(offsetof(RoleEvent, entity) == 0x10, "entity");
static_assert(offsetof(RoleEvent, flags) == 0x14, "flags");

}
}

#endif
