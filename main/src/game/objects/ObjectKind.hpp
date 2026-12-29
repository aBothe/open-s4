/* game/objects/ObjectKind.hpp - ObjectKind */
#ifndef S4R_GAME_OBJECTS_OBJECTKIND_HPP
#define S4R_GAME_OBJECTS_OBJECTKIND_HPP

#include <stdint.h>

namespace game::simulation {

/* The kind of a shared object: the byte at +0x0A (ObjectBase::kind). Each enumerator is the exact byte value, not a bit:
   0x0A is a building and 0x02 a vehicle. Some kinds have two values (vehicle, building), as the code compares them. */
enum class ObjectKind : uint8_t {
    None         = 0x00,
    Settler      = 0x01,
    Vehicle      = 0x02,
    VehicleAlt   = 0x04,
    Building     = 0x08,
    BuildingAlt  = 0x0A,
    Pile         = 0x10,
    DecoObject   = 0x20,
    FlyingEntity = 0x40,
    Animal       = 0x80,
};
static_assert(sizeof(ObjectKind) == 1, "the kind is one byte");

} /* namespace game::simulation */

#endif
