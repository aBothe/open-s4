/**
 * @file CVehicle.cpp
 * @brief CVehicle
 * @details
 *   `src/game/objects/CVehicle.cpp` (with `CVehicle.hpp`)
 *   CVehicle::TakeDamage (0x46AAD0, the shared vehicle damage slot 8). Calls ObjectBase::SubHealth (0x4728D0, rebuilt) and
 *   the health getter (vtable slot 10, ObjectBase::GetHealth, rebuilt). The event send at zero health goes to the event
 *   manager at 0xA32A28 (not rebuilt).
 */
#include "s4.h"
#include "game/objects/CVehicle.hpp"

namespace game::simulation {

/* the event manager (the global at 0xA32A28 holds its pointer; its +0x24 object is the sender, whose slot 4 sends) */
#define VEHICLE_EVENT_MANAGER_GLOBAL ((void **)(uintptr_t)0x00A32A28)
#define VEHICLE_EVENT_SENDER_OFFSET 0x24
/* the event sent when a vehicle's health reaches zero (its meaning is not named yet) */
#define VEHICLE_ZERO_HEALTH_EVENT 0x5B
/* the first argument of that event send (not named yet) */
#define VEHICLE_ZERO_HEALTH_EVENT_ARG 0x3F
/* the sender's slot for the event (0x10 / 4) */
#define VEHICLE_EVENT_SEND_SLOT 4
/* the health getter's virtual slot (0x28 / 4) */
#define VEHICLE_GET_HEALTH_SLOT 10

/* 0x46AAD0: the amount above the type's cap is halved (at least 1) and taken from the health */
void CVehicle::TakeDamage(int amount)
{
    if (amount <= 0) {
        return;
    }
    /* the cap: the int at +0x34 of the type data (the pointee's type is not named) */
    int cap = *(int *)((uint8_t *)typeData + 0x34);
    int damage = 1;
    if (amount > cap && amount - cap > 1) {
        damage = (amount - cap) >> 1;
    }
    /* the position is read before the damage, as the original does */
    const game::map::MapPosition pos0 = pos;
    SubHealth(damage);
    if (((unsigned(CC_THISCALL *)(void *))VFUNC(this, VEHICLE_GET_HEALTH_SLOT))(this) != 0) {
        return;
    }
    /* the original passes (pos >> 16) and (pos & 0xFFFF) as the third and fourth arguments */
    void *manager = *VEHICLE_EVENT_MANAGER_GLOBAL;
    void *sender = *(void **)((uint8_t *)manager + VEHICLE_EVENT_SENDER_OFFSET);
    /* seven arguments: the original pushes 0, 0, 0 and then the position words, the event and its first argument */
    ((void (CC_THISCALL *)(void *, int, int, int, int, int, int, int))VFUNC(sender, VEHICLE_EVENT_SEND_SLOT))(
        sender, VEHICLE_ZERO_HEALTH_EVENT_ARG, VEHICLE_ZERO_HEALTH_EVENT, pos0.FineX(), pos0.FineY(), 0, 0, 0);
}

}

void CC_THISCALL S4R_CVehicle_TakeDamage(game::simulation::CVehicle *self, int amount)
{
    self->TakeDamage(amount);
    S4R_NO_TAIL_JUMP();
}
