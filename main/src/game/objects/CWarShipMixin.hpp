/* game/objects/CWarShipMixin.hpp - the mixin sub-object of the warships (RTTI: CWarShip, the second base at offset 0xA8;
   vtable 0x5CB238; the primary vtable 0x5CB250 belongs to CWarShip itself, and the other warship kinds share these slots).
   The class name is a guess from the RTTI record, the same as CCatapultMixin: every slot forwards to the owning vehicle, which
   sits at this-0xA8 (the constructor stores the mixin vtable at owner+0xA8 and calls the base init 0x47B350 on it).
   Slot 0 is the shared stub 0x47B350, so only slots 1 to 3 are rebuilt here. Slot 4 (0x46D560) calls
   0x46A420 on the owner (this-0xA8). */
#ifndef S4R_CWARSHIPMIXIN_HPP
#define S4R_CWARSHIPMIXIN_HPP

#include "msvc6.h"
#include "game/objects/CVehicle.hpp"

#include "game/roles/CWarriorBehavior.hpp"

namespace game::simulation {

class CWarShipMixin : public game::roles::CWarriorBehavior {
public:
    /* The virtual table 0x5CB238 (each race has its own copy with the same bodies): slot 0 is the warrior behaviour's Init. */
    uint32_t VirtualSlot1(ObjectBase *settler) override;                                         /* 1: 0x46D4F0 */
    uint32_t VirtualSlot2(ObjectBase *settler) override;                                         /* 2: 0x46D4C0 */
    uint32_t VirtualSlot3(ObjectBase *settler, uint32_t targetId, uint32_t engageMode) override; /* 3: 0x46D520 */
    void VirtualSlot4(ObjectBase *settler) override;                                             /* 4: 0x46D560 */

    uint8_t loadFromPile; /* +0x18 (owner +0xC0): as CCatapultMixin::loadFromNeighbourPileEnabled */

    /* 0x46D4F0 (thiscall, one stack argument, not read; ret 4): virtual slot 1 of the mixin. Asks the owner's walker
       (CVehicle::walker, +0x54) for the state of its position (walker slot 3, one argument: the packed position, +0x18).
       The result goes to AdvanceWalkResult with the flag 0. Returns the owner's byte +0x64 (flags64).
       The name is a guess, as for CCatapultMixin::Slot1. */
    uint32_t Slot1(uint32_t unusedA);

    /* 0x46D4C0 (thiscall, one stack argument, not read; ret 4): virtual slot 2 of the mixin. Unlike the catapult, there is no
       map bounds check: the walker's slot 4 always gets the position and 0, and its result goes to AdvanceWalkResult with the
       flag 0. Returns the owner's byte +0x64. The name is a guess. */
    uint32_t Slot2(uint32_t unusedA);

    /* 0x46D520 (thiscall, three stack arguments, the first and third not read; ret 0xC): virtual slot 3 of the mixin. The second
       argument is an object id: the owner turns toward it (TurnTowardObject), its graphics job becomes 1 (SetGfxJob), its kind
       byte becomes 0x10 and the logic update is registered with the sum of the turn distance (+0x65) and the byte +0x69, read
       after the two calls above. The name is a guess. */
    void Slot3(uint32_t unusedA, uint32_t id, uint32_t unusedC);

    /* 0x46D560 (thiscall, one stack argument, not read; ret 4): virtual slot 4 of the mixin. The original is
       `add ecx, 0xFFFFFF58` (-0xA8, the owner offset) and then calls CVehicle::StepRecordRing (0x46A420), so the object it
       steps is the owner. */
    void Slot4(uint32_t unusedA);

};
static_assert(sizeof(CWarShipMixin) == 0x1C, "the warship mixin is 0x1C bytes");

}

/* the hook entries (thiscall; the stack arguments are callee-popped, see the ret sizes above) */
uint32_t CC_THISCALL S4R_CWarShipMixin_Slot1(game::simulation::CWarShipMixin *self, uint32_t unusedA);
uint32_t CC_THISCALL S4R_CWarShipMixin_Slot2(game::simulation::CWarShipMixin *self, uint32_t unusedA);
void CC_THISCALL S4R_CWarShipMixin_Slot3(game::simulation::CWarShipMixin *self, uint32_t unusedA, uint32_t id, uint32_t unusedC);
void CC_THISCALL S4R_CWarShipMixin_Slot4(game::simulation::CWarShipMixin *self, uint32_t unusedA);

#endif
