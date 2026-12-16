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

    /* 0x467D30 (thiscall, no arguments; ret 0): the sprite frame of the vehicle's health. The health (virtual slot 10, the
       health getter) times 7, divided by the dword at +0x30 of the type data (the name is a guess from its use: the maximum
       health); the frame is the dword 7 - q of the table of eight frames at 0x62C2D4 (0x51 .. 0x58). A type without a
       divisor (no type data or a zero dword) gives 0. Not checked: a health above the divisor gives q > 7, which the original
       reads below the table (kept). Called by the ferry and transport step slots and by 0x467600 (the ship step). */
    int HealthFrame();

    /* 0x46A020 (thiscall, no arguments; ret 0): advances the vehicle's motion by the time since the last call (the clock is
       the dword at +0x20 of the object at 0xA32A04, kept at +0x2C of the vehicle). Only the kinds 6, 16 and 17 (the byte at
       +0x67) move: kind 16 keeps the remainder of its step counter at +0x24; kinds 6 and 17 step the position through
       0x479FF0, after the move 0x46A160 (both not rebuilt) has run for a vehicle whose byte at +0x65 is set. The move of
       kinds 6 and 17 depends on the flag 0x40000 of the state dword at +0x14. */
    void AdvanceMotion();

    /* 0x469250 (thiscall, no arguments; ret 0): the base destructor body of the vehicles (CVehicle vtable 0x5CA9AC). It
       sets the vtable, erases every node of the list at +0x98 (the erase 0x420500 per node, not rebuilt; the sentinel at
       +0x9C, the size at +0xA0), frees the sentinel and the buffer at +0x8C (the free 0x5AFEF6), clears +0x8C..+0x96, and
       then runs the MovingEntity base destructor (0x479CD0, not rebuilt). The original's SEH frame is left out: nothing in
       the body throws. */
    void DestroyBase();

    void *typeData;                  /* +0x60: the vehicle type's data; its int at +0x34 is the damage cap (the type struct is not named) */
    uint8_t pad64[0x67 - 0x64];        /* +0x64..+0x66 */
    uint8_t kindByte;                  /* +0x67: the vehicle's state byte (0x11 and 0 are read by 0x46AA00) */
};

static_assert(offsetof(CVehicle, typeData) == 0x60, "typeData");
static_assert(offsetof(CVehicle, kindByte) == 0x67, "kindByte");

}

/* the hook entry (thiscall; ret 4) */
void CC_THISCALL S4R_CVehicle_TakeDamage(game::simulation::CVehicle *self, int amount);
int CC_THISCALL S4R_CVehicle_HealthFrame(game::simulation::CVehicle *self);
void CC_THISCALL S4R_CVehicle_AdvanceMotion(game::simulation::CVehicle *self);
void CC_THISCALL S4R_CVehicle_DestroyBase(game::simulation::CVehicle *self);

#endif
