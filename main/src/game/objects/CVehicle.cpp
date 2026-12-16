/**
 * @file CVehicle.cpp
 * @brief CVehicle
 * @details
 *   `src/game/objects/CVehicle.cpp` (with `CVehicle.hpp`)
 *   CVehicle::TakeDamage (0x46AAD0, the shared vehicle damage slot 8). Calls ObjectBase::SubHealth (0x4728D0, rebuilt) and
 *   the health getter (vtable slot 10, ObjectBase::GetHealth, rebuilt). The event send at zero health goes to the event
 *   manager at 0xA32A28 (not rebuilt).
 *   CVehicle::HealthFrame (0x467D30, thiscall, no arguments): the sprite frame of the health, from the table 0x62C2D4
 *   (see CVehicle.hpp). Its callers are the ferry and transport step slots (0x466E00, 0x468E20, not rebuilt) and the
 *   ship step 0x467600 (not rebuilt).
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
/* the table of the eight health frames of a vehicle (dwords; 0x51 .. 0x58 in the game) */
#define VEHICLE_HEALTH_FRAME_TABLE 0x0062C2D4u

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
        sender, VEHICLE_ZERO_HEALTH_EVENT_ARG, VEHICLE_ZERO_HEALTH_EVENT, pos0.X(), pos0.Y(), 0, 0, 0);
}

/* 0x467D30: the frame of the vehicle's sprite by its health; the eight frames of the game's table (see the header) */
int CVehicle::HealthFrame()
{
    if (typeData == nullptr) {
        return 0;
    }
    /* the divisor at +0x30 of the type data (the type struct is not named; the name is a guess from its use) */
    const uint32_t divisor = *(const uint32_t *)((const uint8_t *)typeData + 0x30);
    if (divisor == 0) {
        return 0;
    }
    const uint32_t health = ((unsigned(CC_THISCALL *)(void *))VFUNC(this, VEHICLE_GET_HEALTH_SLOT))(this);
    const uint32_t q = (health * 7u) / divisor;
    const uint32_t index = 7u - q;
    return *(const int *)(uintptr_t)(VEHICLE_HEALTH_FRAME_TABLE + index * 4u);
}

}

void CC_THISCALL S4R_CVehicle_TakeDamage(game::simulation::CVehicle *self, int amount)
{
    self->TakeDamage(amount);
    S4R_NO_TAIL_JUMP();
}

int CC_THISCALL S4R_CVehicle_HealthFrame(game::simulation::CVehicle *self)
{
    const int frame = self->HealthFrame();
    S4R_NO_TAIL_JUMP();
    return frame;
}
