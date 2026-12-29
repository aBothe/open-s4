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

#include "game/simulation/CObjectList.hpp"
#include "msvc6.h"
#include "game/objects/CVehicle.hpp"

namespace game::simulation {

class CCatapultMixin {
public:
    /* the dword at 0x778A50: the highest index of the object table that the kind 5 step accepts (the name is a guess) */
    static uint32_t &IndexLimit() { return reinterpret_cast<uint32_t &>(game::simulation::CObjectList::LastId()); }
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

    /* 0x47BB20 (thiscall, one stack argument: the owner; ret 4): the callback of kind 0 in StepState. It calls the mixin's virtual
       slot 2 with the same this and the argument, and returns the eax that call leaves. */
    uint32_t CallSlot2(uint32_t owner);

    /* 0x47BB30 (thiscall, one stack argument: the owner vehicle; ret 4): the callback of kinds 1 and 4 in StepState. When bit 0 of
       +0x09 is set, it clears that bit and calls the walker's virtual slot 2 with the dword at +0x0C and the flags (+0x10 and 0x1060,
       with 0x2000 set). Then it calls the mixin's virtual slot 1 with the owner and returns that eax; when the eax has a bit of 0x70,
       the kind byte at +0x08 becomes 8. */
    uint32_t Callback1(game::simulation::CVehicle *owner);

    /* 0x47BB80 (thiscall, one stack argument: the owner vehicle; ret 4): the callback of kind 7 in StepState. The target (the
       object id at dword0C) must be set and carry flag 0x2000000; then a target more than 9 hex cells away first gets 0x47C010
       (SendWalkerToTarget, owner and target position) and the virtual slot 1, a nearer one the virtual slot 2. Otherwise the virtual
       slot 4 is called. Each path returns the eax of its call. */
    uint32_t Callback7(game::simulation::CVehicle *owner);

    /* 0x47C010 (thiscall, two stack arguments: the owner vehicle and the target position, packed; ret 8; the answer is eax): the
       hex distance from the owner to the target (dist). The walker's goal (its virtual slot 11, -1 for none) is read first. Nothing
       is sent when the goal is at or above 0, dist is more than 4 and the distance from the target to the goal is 2 or less.
       Otherwise the walker's slot 2 (CallSetPosition) gets the target and the flags ((walkFlags & 0x1060) | 0x2000). Returns dist.
       The name is a guess. */
    int32_t SendWalkerToTarget(game::simulation::CVehicle *owner, uint32_t targetPos);

    /* 0x47BC10 (thiscall, three stack arguments: the owner vehicle, the clock, the flags; ret 0xC): the state step of the
       mixin (the name is a guess). It switches on the kind byte at +0x08 (0 to 8): kinds 0, 1 and 7 pick a callback
       (0x47BB20, 0x47BB30 or 0x47BB80) and kind 4 calls 0x47BB30; kind 5 searches the object table and forwards to the
       walker and the mixin's slots; the other kinds and the values above 8 call the mixin's slot 4. The eax left by the
       original is the result of the last call it made; StepState returns the same value. Callees by address: the
       callbacks, 0x47B630 (cdecl), 0x47D090, 0x47D4B0 and 0x47D450 (thiscall), all members here. See CCatapultMixin.cpp. */
    uint32_t StepState(game::simulation::CVehicle *owner, uint32_t clock, uint32_t flags);
    /* 0x47D4B0 (thiscall on the mixin, two stack arguments: the owner and the entry; ret 8; the answer is eax): the steps 0 .. the
       last step of the ring of the table's radius (StepTable::distanceLimit; LastStepOfRing inclusive) are tried from the entry's
       cell. A cell inside the map that util::PointAcceptedForKind accepts for the owner's type gives its packed position
       (y << 16) + x; none gives 0. */
    uint32_t FindAcceptedCell(game::simulation::ObjectBase *owner, game::simulation::ObjectBase *entry);
    /* 0x4639E0 (slot 10, thiscall, no argument, ret 0): a jump to NotifyOwnerObject (0x46E0D0) with the same this (the mixin's
       address, as the original passes it). Shared by the four other catapult kinds (their mixin vtables list it too). */
    void NotifyOwner();

    /* 0x47B630 (cdecl, two stack arguments: the entry and the value; ret 0): a static test of the entry's type, kind and flags
       against the value (see CCatapultMixin.cpp). It does not use the mixin. Returns 0 or 1 in eax. */
    static uint32_t TargetFilter(game::simulation::ObjectBase *entry, uint32_t value);
    /* 0x47D450 (thiscall, two stack arguments: the owner and the entry; ret 8): 1 when the hex distance between their positions
       lies between the table's +0x1C and +0x20 (+0x20 is one more for an entry of kind 4). Returns 0 or 1 in eax. */
    uint32_t InRange(game::simulation::ObjectBase *from, game::simulation::ObjectBase *target);

    /* the result of FindBestTarget (0x47D090) */
    struct TargetSearch {
        uint32_t targetId;     /* +0x00: the best target (0: none) */
        uint32_t score;        /* +0x04: its class priority, plus 10 inside the range */
        uint32_t distance;     /* +0x08: its distance */
        uint32_t nearDistance; /* +0x0C: the distance of the nearest enemy unit of a class priority of 4 or more */
    };
    /* 0x47D090 (thiscall, two stack arguments: the owner and the result; ret 8): the best target in the blocks within 31
       cells of the owner, by the record's class priorities */
    void FindBestTarget(game::simulation::ObjectBase *owner, TargetSearch *result);

    void    *vtbl;       /* +0x00 (owner +0xB0) */
    void    *table04;    /* +0x04: the object the state step reads (its +0x10, +0x14, +0x20 and the 16 dwords at +0x28); the name is not known */
    uint8_t  kind08;     /* +0x08: the state kind (0 to 8) that StepState switches on */
    uint8_t  flags09;    /* +0x09: bit 0 is set by StepState on the paths that change the state */
    uint16_t index0A;    /* +0x0A: the object table index of the current target (0 when none) */
    uint32_t dword0C;    /* +0x0C (owner +0xBC): second argument of the mixin's slot 0 (meaning not known); the count of StepState */
    uint32_t walkFlags;  /* +0x10 (owner +0xC0): third argument of slot 0; the flags word passed to CallSetPosition (masked with 0x1060, plus 0x2000) and read by StepState */
    uint32_t nextSearchClock; /* +0x14: the clock before which StepState does not search for a target again (it stores the clock plus 0x14, or plus 0x28 when nothing was found) */
    uint8_t  loadFromNeighbourPileEnabled; /* +0x18 (owner +0xC8): LoadFromNeighbourPile returns at once while it is 0 (CCatapult.cpp) */
    uint8_t  pad19[0x1C - 0x19];
    int32_t  targetId;   /* +0x1C (owner +0xCC): the object id of the target */
};
static_assert(offsetof(CCatapultMixin, dword0C) == 0x0C, "dword0C");
static_assert(offsetof(CCatapultMixin, loadFromNeighbourPileEnabled) == 0x18, "loadFromNeighbourPileEnabled");
static_assert(sizeof(CCatapultMixin) == 0x20, "the mixin is 0x20 bytes");

}

/* the hook entries (thiscall; the stack arguments are callee-popped, see the ret sizes above) */
uint32_t CC_THISCALL S4R_CCatapultMixin_Slot1(game::simulation::CCatapultMixin *self, uint32_t unusedA);
uint32_t CC_THISCALL S4R_CCatapultMixin_Slot2(game::simulation::CCatapultMixin *self, uint32_t unusedA);
void CC_THISCALL S4R_CCatapultMixin_Slot3(game::simulation::CCatapultMixin *self, uint32_t unusedA, uint32_t id, uint32_t unusedC);
void CC_THISCALL S4R_CCatapultMixin_Slot4(game::simulation::CCatapultMixin *self, uint32_t unusedA);
uint32_t CC_THISCALL S4R_CCatapultMixin_CallSlot2(game::simulation::CCatapultMixin *self, uint32_t owner); /* 0x47BB20 (ret 4) */
uint32_t CC_THISCALL S4R_CCatapultMixin_Callback1(game::simulation::CCatapultMixin *self, game::simulation::CVehicle *owner); /* 0x47BB30 (ret 4) */
uint32_t CC_THISCALL S4R_CCatapultMixin_Callback7(game::simulation::CCatapultMixin *self, game::simulation::CVehicle *owner); /* 0x47BB80 (ret 4) */
int32_t CC_THISCALL S4R_CCatapultMixin_SendWalkerToTarget(game::simulation::CCatapultMixin *self, game::simulation::CVehicle *owner, uint32_t targetPos); /* 0x47C010 (ret 8) */
uint32_t CC_CDECL S4R_CCatapultMixin_TargetFilter(game::simulation::ObjectBase *entry, uint32_t value); /* 0x47B630 (cdecl, ret 0) */
uint32_t CC_THISCALL S4R_CCatapultMixin_InRange(game::simulation::CCatapultMixin *self, game::simulation::ObjectBase *from, game::simulation::ObjectBase *target); /* 0x47D450 (ret 8) */
void CC_THISCALL S4R_CCatapultMixin_NotifyOwner(game::simulation::CCatapultMixin *self); /* 0x4639E0 (slot 10, ret 0) */
uint32_t CC_THISCALL S4R_CCatapultMixin_StepState(game::simulation::CCatapultMixin *self, void *owner, uint32_t clock, uint32_t flags); /* 0x47BC10 (ret 0xC; eax kept) */
void CC_THISCALL S4R_CCatapultMixin_FindBestTarget(game::simulation::CCatapultMixin *self, game::simulation::ObjectBase *owner, game::simulation::CCatapultMixin::TargetSearch *result); /* 0x47D090 (ret 8) */
uint32_t CC_THISCALL S4R_CCatapultMixin_FindAcceptedCell(game::simulation::CCatapultMixin *self, game::simulation::ObjectBase *owner, game::simulation::ObjectBase *entry); /* 0x47D4B0 (ret 8) */

#endif
