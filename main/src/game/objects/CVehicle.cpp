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
/* the CVehicle vtable, the list erase (ecx = list, two stack arguments: the out iterator and the node; ret 8), the
   MovingEntity base destructor (0x479CD0) and the layout of the list and buffer fields of the destructor */
#define VEHICLE_VTBL                ((void *)0x005CA9ACu)
#define VEHICLE_LIST_ERASE_ADDR     0x00420500u
#define VEHICLE_BASE_DESTRUCT_ADDR  0x00479CD0u
#define VEHICLE_OFF_LIST            0x98u   /* the list object: its sentinel at +0x9C, its size at +0xA0 */
#define VEHICLE_OFF_SENTINEL        0x9Cu
#define VEHICLE_OFF_SIZE            0xA0u
#define VEHICLE_OFF_BUFFER          0x8Cu   /* a buffer and its end and capacity words at +0x90 and +0x94 */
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

/* 0x46A020: the motion of the vehicle by the clock. The raw offsets are those of the original (see CVehicle.hpp). */
#define VEHICLE_CLOCK_GLOBAL ((uint32_t)0x00A32A04u)  /* holds the pointer to the clock object */
#define VEHICLE_CLOCK_OFFSET 0x20
#define VEHICLE_OFF_LAST_CLOCK 0x2C
#define VEHICLE_OFF_STATE 0x14
#define VEHICLE_OFF_STEP24 0x24
#define VEHICLE_OFF_FLAG64 0x64
#define VEHICLE_OFF_MOVING65 0x65
#define VEHICLE_OFF_KIND67 0x67
#define VEHICLE_OFF_COUNTER68 0x68
#define VEHICLE_OFF_DIV69 0x69
#define VEHICLE_OFF_DIV6A 0x6A
#define VEHICLE_STATE_FLAG_40000 0x00040000u
/* the helpers (thiscall; not rebuilt): 0x46A160 gets the time and returns the part of it that moves (eax); 0x479FF0
   gets the distance of the step */
#define VEHICLE_HELPER_46A160 0x0046A160u
#define VEHICLE_HELPER_479FF0 0x00479FF0u

void CVehicle::AdvanceMotion()
{
    const uint32_t clockObject = *(const uint32_t *)(uintptr_t)VEHICLE_CLOCK_GLOBAL;
    const uint32_t clock = *(const uint32_t *)(uintptr_t)(clockObject + VEHICLE_CLOCK_OFFSET);
    uint8_t *raw = (uint8_t *)this;
    uint32_t delta = clock - *(uint32_t *)(raw + VEHICLE_OFF_LAST_CLOCK);
    if (delta == 0) {
        return;
    }
    *(uint32_t *)(raw + VEHICLE_OFF_LAST_CLOCK) = clock;
    if (raw[VEHICLE_OFF_MOVING65] != 0) {
        delta = ((unsigned(CC_THISCALL *)(void *, uint32_t))(uintptr_t)VEHICLE_HELPER_46A160)(this, delta);
        if (delta == 0) {
            return;
        }
    }
    const uint8_t kind = raw[VEHICLE_OFF_KIND67];
    if (kind == 16) {
        /* kind 16: the counter at +0x24 keeps the remainder of its step (the step is the modulus at +0x69) */
        raw[VEHICLE_OFF_STEP24] = (uint8_t)((raw[VEHICLE_OFF_STEP24] + delta) % raw[VEHICLE_OFF_DIV69]);
        return;
    }
    if (kind != 6 && kind != 17) {
        return;
    }
    /* kinds 6 and 17: nothing moves when bit 3 of the byte at +0x64 is set */
    if (raw[VEHICLE_OFF_FLAG64] & 8) {
        return;
    }
    uint32_t remainder;
    if ((*(const uint32_t *)(raw + VEHICLE_OFF_STATE) & VEHICLE_STATE_FLAG_40000) == 0) {
        remainder = (raw[VEHICLE_OFF_STEP24] + delta) % raw[VEHICLE_OFF_DIV69];
    } else {
        /* the second counter at +0x68 with the modulus of twice the one at +0x69; the step's half is kept at +0x24 */
        const uint32_t modulus = (uint32_t)raw[VEHICLE_OFF_DIV69] << 1;
        remainder = (raw[VEHICLE_OFF_COUNTER68] + delta) % modulus;
        raw[VEHICLE_OFF_COUNTER68] = (uint8_t)remainder;
        remainder >>= 1;
    }
    raw[VEHICLE_OFF_STEP24] = (uint8_t)remainder;
    const uint32_t distance = (delta << 8) / raw[VEHICLE_OFF_DIV6A];
    ((void (CC_THISCALL *)(void *, uint32_t))(uintptr_t)VEHICLE_HELPER_479FF0)(this, distance);
}

}

/* 0x469250 (thiscall, no arguments; ret 0): the body of the vehicle base destructor (see CVehicle.hpp). The list
   erase is 0x420500 per node, from the head's successor on; the next node is read before the erase, as the original. */
void game::simulation::CVehicle::DestroyBase()
{
    *(void **)this = VEHICLE_VTBL;

    uint8_t *self = (uint8_t *)this;
    void **sentinel = *(void ***)(self + VEHICLE_OFF_SENTINEL);
    void **node = (void **)sentinel[0];
    while (node != sentinel) {
        void **next = (void **)node[0];
        void *out = nullptr;
        ((void (CC_THISCALL *)(void *, void **, void **))(uintptr_t)VEHICLE_LIST_ERASE_ADDR)(self + VEHICLE_OFF_LIST, (void **)&out, node);
        node = next;
    }

    game_delete(sentinel);
    *(void **)(self + VEHICLE_OFF_SENTINEL) = nullptr;
    *(uint32_t *)(self + VEHICLE_OFF_SIZE) = 0;

    game_delete(*(void **)(self + VEHICLE_OFF_BUFFER));
    *(void **)(self + VEHICLE_OFF_BUFFER) = nullptr;
    *(void **)(self + 0x90) = nullptr;
    *(void **)(self + 0x94) = nullptr;

    ((void (CC_THISCALL *)(void *))(uintptr_t)VEHICLE_BASE_DESTRUCT_ADDR)(this);
}

void CC_THISCALL S4R_CVehicle_DestroyBase(game::simulation::CVehicle *self)
{
    self->DestroyBase();
    S4R_NO_TAIL_JUMP();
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

void CC_THISCALL S4R_CVehicle_AdvanceMotion(game::simulation::CVehicle *self)
{
    self->AdvanceMotion();
    S4R_NO_TAIL_JUMP();
}
