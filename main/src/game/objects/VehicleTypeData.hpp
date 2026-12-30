/* game/objects/VehicleTypeData.hpp - VehicleTypeData: the record of a vehicle type, at CVehicle::typeData (+0x60). The name
   and the field names are guesses from the readers; only the fields the rebuilt code reads are named. */
#ifndef S4R_GAME_OBJECTS_VEHICLETYPEDATA_HPP
#define S4R_GAME_OBJECTS_VEHICLETYPEDATA_HPP

#include <stdint.h>
#include <stddef.h>

namespace game::simulation {

struct VehicleTypeData {
    uint8_t  boards;         /* +0x00: the XML Boards; the start value of CVehicle::byte74 */
    uint8_t  pad01[3];
    uint8_t  ironbars;       /* +0x04: the XML Ironbars; the start value of CVehicle::byte76 */
    uint8_t  pad05[0x08 - 0x05];
    uint8_t  kind08;         /* +0x08: the ObjectKind byte of a new vehicle */
    uint8_t  pad09[0x10 - 0x09];
    uint32_t flags10;        /* +0x10: or-ed into field14 of a new vehicle */
    uint32_t walkerKind14;   /* +0x14: the kind argument of CWalking::Create */
    uint32_t job18;          /* +0x18: the graphics job of the standing vehicle */
    uint32_t job1C;          /* +0x1C: the sprite job when the table entry's first word is 0 */
    uint32_t jobBase20;      /* +0x20: else this + the word - 1 */
    uint8_t  kindAfterWalk;  /* +0x24: the kind byte a ship takes after a walked record (CShip, kinds 6 to 8) */
    uint8_t  pad25[0x28 - 0x25];
    uint32_t flags28;        /* +0x28: or-ed into the vehicle's field14 */
    uint8_t  walkSteps;      /* +0x2C: the XML WalkSteps; the start value of CVehicle::stepDivisor6A */
    uint8_t  pad2D[0x30 - 0x2D];
    uint32_t hitpoints;      /* +0x30: the XML Hitpoints, stored halved; the divisor of the health frame (the maximum health) */
    int32_t  damageCap34;    /* +0x34: TakeDamage halves the amount above it */
    int32_t  scale38;        /* +0x38: the multiplier of the flagged-event damage (0x469EA0: (base * scale38 + 127) >> 8) */
    uint32_t arg3C;          /* +0x3C: the first argument of the event send of 0x469EA0 (meaning not known) */
    uint32_t arg40;          /* +0x40: the first argument of the second send of 0x469EA0, sent only when not 0 */
    uint32_t arg44;          /* +0x44: the second argument of that second send */
    uint32_t turnEventBase;  /* +0x48: plus the turn distance, the argument of the 0xA32A28 event (CVehicle::TurnTo; the event's meaning is not known) */
    uint32_t delay4C;        /* +0x4C: added to the tick by SetField70 */
    uint32_t ownerRef50;     /* +0x50: the reference FindOwnedNeighbour matches */
    uint32_t ammoCapacity54; /* +0x54: the cap of CVehicle::ammoCount */
    uint8_t  present58;      /* +0x58: set to 1 by CVehicleInfoMgr::Init for each record it fills (the name is a guess) */
    uint8_t  pad59[0x5C - 0x59];

    /* the type table at 0x7320C8 (92-byte records; index = word0C + 6 * race). Guess: the table is filled by CVehicleInfoMgr::Init. */
    static VehicleTypeData &At(uint32_t index) { alignas(4) static uint8_t storage[0xAC8]; return reinterpret_cast<VehicleTypeData *>(storage)[index]; }
};
static_assert(sizeof(VehicleTypeData) == 0x5C, "the type table entries are 0x5C bytes");
static_assert(offsetof(VehicleTypeData, ironbars) == 0x04, "ironbars");
static_assert(offsetof(VehicleTypeData, walkerKind14) == 0x14, "walkerKind14");
static_assert(offsetof(VehicleTypeData, job18) == 0x18, "job18");
static_assert(offsetof(VehicleTypeData, walkSteps) == 0x2C, "walkSteps");
static_assert(offsetof(VehicleTypeData, kindAfterWalk) == 0x24, "kindAfterWalk");
static_assert(offsetof(VehicleTypeData, flags28) == 0x28, "flags28");
static_assert(offsetof(VehicleTypeData, hitpoints) == 0x30, "hitpoints");
static_assert(offsetof(VehicleTypeData, scale38) == 0x38, "scale38");
static_assert(offsetof(VehicleTypeData, arg3C) == 0x3C, "arg3C");
static_assert(offsetof(VehicleTypeData, arg40) == 0x40, "arg40");
static_assert(offsetof(VehicleTypeData, arg44) == 0x44, "arg44");
static_assert(offsetof(VehicleTypeData, turnEventBase) == 0x48, "turnEventBase");
static_assert(offsetof(VehicleTypeData, ammoCapacity54) == 0x54, "ammoCapacity54");

} /* namespace game::simulation */

#endif
