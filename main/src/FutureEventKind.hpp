/* FutureEventKind.hpp - the kind argument of CFutureEvents::Schedule (see CFutureEvents.hpp).
 *
 * Schedule takes the kind as a dword, but only its low byte is stored, as the kind byte +0 of the record. Kind 0 means a free
 * record, so Schedule refuses it (it tests the full dword). When a record of a kind below 10 expires, Sweep runs the handler
 * at 0x6501BC[kind]; kinds 10 and up expire without one. Each kind is named after what its handler does.
 */
#pragma once

#include <stdint.h>

/* the value is the dword the caller passes (the stack argument of Schedule, ret 0x14); the record keeps only the low byte */
enum class FutureEventKind : uint32_t {
    None               = 0, /* refused by Schedule: 0 marks a free record */
    ChangeObjectFlags  = 1, /* 0x4A4D90: sets the bits of the first value, clears those of the second */
    AttackObject       = 2, /* 0x4A4DD0: ApplyAttack (the damage arrives) */
    CastSpell          = 3, /* 0x4A4E10: the priest's spell takes effect */
    SpreadGround       = 4, /* 0x4A4E30: a ground type spreads over a ring of cells */
    DemolishBuilding   = 5, /* 0x4A5350 */
    LaunchVehicleShot  = 6, /* 0x4A5380: a vehicle that has turned to its target launches the shot */
    ContinueAnimalMove = 7, /* 0x4A53D0: a butterfly, bird, seagull or duck effect starts its next move */
    EnslaveSettler     = 8, /* 0x4A5400: the shaman's target is replaced by a slave */
    FreeSlave          = 9, /* 0x4A5590: a slave that dies is replaced by a carrier of the given player */
};
static_assert(sizeof(FutureEventKind) == 4, "Schedule takes the kind as a dword");
