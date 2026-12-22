/* game/objects/CCatapultMixin.hpp - the mixin sub-object of the catapults (RTTI: CCatapult, the second base at offset 0xB0;
   vtable 0x5C9D40; the primary vtable 0x5C9D58 belongs to CCatapult itself, and the four other catapult kinds have their own
   pairs at 0x5C9E44 / 0x5C9F48 / 0x5CA04C / 0x5CA150, which share these slots). The class name is a guess from the RTTI
   record: the mixin holds no fields of its own that are named yet, and every slot forwards to the owning vehicle, which sits
   at this-0xB0 (the constructor 0x463700 stores the mixin vtable at owner+0xB0 and calls the base init 0x47B320 on it).
   Slot 0 is the shared stub 0x47B350 and slot 5 is not code (the locator of the primary vtable), so only slots 1 to 4 are
   rebuilt here. Slot 4 (0x464250) calls the donkey helper 0x449050 (not rebuilt, called through its address) and the carrier
   function CCarrierRole::SetSettlerTarget (0x446730). */
#ifndef S4R_CCATAPULTMIXIN_HPP
#define S4R_CCATAPULTMIXIN_HPP

#include "msvc6.h"
#include "game/objects/CVehicle.hpp"

namespace game::simulation {

class CCatapultMixin {
public:
    /* 0x4641E0 (thiscall, one stack argument, not read; ret 4): virtual slot 1 of the mixin. Asks the owner's walker
       (CVehicle::walker, +0x54) for the state of its position (walker slot 3, one argument: the packed position of the
       owner, +0x18). The result goes to AdvanceWalkResult with the flag 0. Returns the owner's byte +0x64 (flags64).
       The name is a guess: the slot has no meaning yet beyond "walk the position and advance". */
    uint32_t Slot1(uint32_t unusedA);

    /* 0x464190 (thiscall, one stack argument, not read; ret 4): virtual slot 2 of the mixin. When the owner's position is inside
       the map (both the x word and the signed y word below the map size, the global at 0x6829A8), the walker's slot 4 gets
       the position and 0, and its result goes to AdvanceWalkResult with the flag 0. Returns the owner's byte +0x64 in both
       cases. The name is a guess. */
    uint32_t Slot2(uint32_t unusedA);

    /* 0x464210 (thiscall, three stack arguments, the first and third not read; ret 0xC): virtual slot 3 of the mixin. The second
       argument is an object id: the owner turns toward it (TurnTowardObject), its graphics job becomes 0x23 (SetGfxJob), its kind
       byte becomes 0x10 and the logic update is registered with the sum of the turn distance (+0x65) and the byte +0x69, read
       after the two calls above (they change both). The name is a guess. */
    void Slot3(uint32_t unusedA, uint32_t id, uint32_t unusedC);

    /* 0x464250 (thiscall, one stack argument, not read; ret 4): virtual slot 4 of the mixin. The mixin's index word (the int at
       its +0x1C) names an object of the shared list when it is positive. When that object is of kind 1, its role (+0x64) decides:
       role id 0x14 (the donkey) runs the donkey helper 0x449050 (not rebuilt) with the owner's slot 35 result for (1, index); role
       id 1 (the carrier) gets the owner's slot 35 result for (1, the owner's word +8) as its target (CCarrierRole::SetSettlerTarget).
       Then the owner's record ring steps (CVehicle::StepRecordRing), on every path. The name is a guess. */
    void Slot4(uint32_t unusedA);
    /* 0x4639E0 (slot 10, thiscall, no argument, ret 0): a jump to NotifyOwnerObject (0x46E0D0) with the same this (the mixin's
       address, as the original passes it). Shared by the four other catapult kinds (their mixin vtables list it too). */
    void NotifyOwner();

    void    *vtbl;       /* +0x00 (owner +0xB0) */
    uint8_t  pad04[0x0C - 0x04];
    uint32_t dword0C;    /* +0x0C (owner +0xBC): second argument of the mixin's slot 0 (meaning not known) */
    uint32_t dword10;    /* +0x10 (owner +0xC0): third argument of slot 0 */
    uint8_t  pad14[0x18 - 0x14];
    uint8_t  byte18;     /* +0x18 (owner +0xC8): LoadFromNeighbourPile runs while it is set */
    uint8_t  pad19[0x1C - 0x19];
    int32_t  targetId;   /* +0x1C (owner +0xCC): the object id of the target */
};
static_assert(offsetof(CCatapultMixin, dword0C) == 0x0C, "dword0C");
static_assert(offsetof(CCatapultMixin, byte18) == 0x18, "byte18");
static_assert(sizeof(CCatapultMixin) == 0x20, "the mixin is 0x20 bytes");

}

/* the hook entries (thiscall; the stack arguments are callee-popped, see the ret sizes above) */
uint32_t CC_THISCALL S4R_CCatapultMixin_Slot1(game::simulation::CCatapultMixin *self, uint32_t unusedA);
uint32_t CC_THISCALL S4R_CCatapultMixin_Slot2(game::simulation::CCatapultMixin *self, uint32_t unusedA);
void CC_THISCALL S4R_CCatapultMixin_Slot3(game::simulation::CCatapultMixin *self, uint32_t unusedA, uint32_t id, uint32_t unusedC);
void CC_THISCALL S4R_CCatapultMixin_Slot4(game::simulation::CCatapultMixin *self, uint32_t unusedA);
void CC_THISCALL S4R_CCatapultMixin_NotifyOwner(game::simulation::CCatapultMixin *self); /* 0x4639E0 (slot 10, ret 0) */

#endif
