/* game/objects/FlyingPassenger.hpp - one record of a flying entity's passenger list (12 bytes, the element of FlyingPassengerList).
   The field names come from their use in IFlyingEntity::AddPassenger and UnloadPassengers (a guess for the meaning). */
#ifndef S4R_FLYINGPASSENGER_HPP
#define S4R_FLYINGPASSENGER_HPP

#include <stdint.h>

namespace game::simulation {

struct FlyingPassenger {
    uint32_t serial;   /* +0x00: the object's serial (its +0x04) */
    uint32_t id;       /* +0x04: the object's id; the list search compares it */
    uint32_t kindWord; /* +0x08: the object's word +0x0C, zero-extended */
};
static_assert(sizeof(FlyingPassenger) == 0x0C, "FlyingPassenger is 12 bytes");

}

#endif
