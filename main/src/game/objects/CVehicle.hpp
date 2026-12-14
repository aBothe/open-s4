/* game/objects/CVehicle.hpp - a vehicle of the map (a ship, a catapult or a cart family object): the shared damage slot 8 (0x46AAD0).
   The vehicle is a MovingEntity (RTTI: CVehicle derives from IMovingEntity); its damage is the distance-based amount of the hit (see CVehicle::TakeDamage), taken from
   the health by ObjectBase::SubHealth. The vehicle families have their own vtables (CCatapult 0x5C9D58..., CWarShip 0x5CB250,
   CVehicle 0x5CA9AC); slot 8 of CVehicle 0x5CA9AC is this function. The other vehicle classes are not rebuilt yet. */
#ifndef S4R_CVEHICLE_HPP
#define S4R_CVEHICLE_HPP

#include "msvc6.h"
#include "game/objects/MovingEntity.hpp"

namespace game::simulation {

class CVehicle : public MovingEntity {
public:
    /* 0x46AAD0 (thiscall, one argument: the amount of the hit; ret 4): virtual slot 8. A hit with an amount above the
       vehicle's cap (the int at +0x34 of the type data at +0x60) takes half of the excess (at least 1) from the health.
       When the health is then zero, the event 0x5B is sent at the position of the vehicle through the event manager at
       0xA32A28 (its +0x24 object, slot 4; the event's meaning is not named yet). */
    void TakeDamage(int amount);

    uint8_t pad58[0x60 - 0x58];        /* +0x58..+0x5F: not named here (the vehicle's own fields) */
    void *typeData;                    /* +0x60: the vehicle type's data; its int at +0x34 is the damage cap (the type struct is not named) */
    uint8_t pad64[0x67 - 0x64];        /* +0x64..+0x66 */
    uint8_t kindByte;                  /* +0x67: the vehicle's state byte (0x11 and 0 are read by 0x46AA00) */
};

static_assert(offsetof(CVehicle, typeData) == 0x60, "typeData");
static_assert(offsetof(CVehicle, kindByte) == 0x67, "kindByte");

}

/* the hook entry (thiscall; ret 4) */
void CC_THISCALL S4R_CVehicle_TakeDamage(game::simulation::CVehicle *self, int amount);

#endif
