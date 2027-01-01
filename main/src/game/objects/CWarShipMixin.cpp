/**
 * @file CWarShipMixin.cpp
 * @brief CWarShipMixin (the warship's mixin sub-object, see CWarShipMixin.hpp)
 * @details
 *   CWarShipMixin::Slot1 (0x46D4F0), Slot2 (0x46D4C0) and Slot3 (0x46D520): the mixin's virtual slots 1 to 3.
 *   The same shape as the catapult mixin (CCatapultMixin.cpp), with the owner at this-0xA8 instead of this-0xB0.
 *   Each slot forwards to the owning vehicle (AdvanceWalkResult, TurnTowardObject, SetGfxJob and RegisterForLogicUpdate,
 *   all rebuilt) and to the walker at owner+0x54 (CVehicle::walker, a CWalking). The walker's virtual slot 3 (one
 *   argument) and slot 4 (two arguments) are called by their vtable index, as the original does.
 */
#include "msvc6.h"
#include "game/objects/CWarShipMixin.hpp"
#include "game/movement/CWalking.hpp"
#include "game/map/MapPosition.hpp"

using game::tasks::EntityTaskType;
namespace game::simulation {

namespace {

/* the mixin sits 0xA8 bytes into the warship (the constructor stores the mixin vtable at owner+0xA8) */
constexpr uintptr_t kOwnerOffset = 0xA8;

/* the owner vehicle of a mixin */
CVehicle *OwnerOf(CWarShipMixin *self)
{
    return reinterpret_cast<CVehicle *>(reinterpret_cast<uint8_t *>(self) - kOwnerOffset);
}

}

/* 0x46D4F0 (thiscall, one stack argument, not read; ret 4): virtual slot 1. The walker's slot 3 gets the owner's packed
   position (+0x18) and returns a result; AdvanceWalkResult gets that result and the flag 0 (the first push of the original
   stays on the stack after the walker call). Then the owner's byte +0x64 is returned. */
uint32_t CWarShipMixin::Slot1(uint32_t unusedA)
{
    (void)unusedA;
    CVehicle *owner = OwnerOf(this);
    game::movement::CWalking *w = owner->walker;
    const int walkResult = w->CallWalk(static_cast<int>(owner->pos));
    owner->AdvanceWalkResult(static_cast<uint32_t>(walkResult), 0);
    return owner->flags64;
}

/* 0x46D4C0 (thiscall, one stack argument, not read; ret 4): virtual slot 2. The walker's slot 4 gets the position and 0; its
   result goes to AdvanceWalkResult with the flag 0. There is no map bounds check, unlike the catapult's slot 2. The byte +0x64
   is returned. */
uint32_t CWarShipMixin::Slot2(uint32_t unusedA)
{
    (void)unusedA;
    CVehicle *owner = OwnerOf(this);
    const int pos = static_cast<int>(owner->pos);
    game::movement::CWalking *w = owner->walker;
    const int walkResult = w->CallScan(pos, 0);
    owner->AdvanceWalkResult(static_cast<uint32_t>(walkResult), 0);
    return owner->flags64;
}

/* 0x46D520 (thiscall, three stack arguments; ret 0xC): virtual slot 3. The second argument is an object id. The owner turns
   toward it and its graphics job becomes 1; then the logic update is registered with the turn distance (+0x65) plus the byte
   +0x69 (read after the two calls, which change it), and the kind byte becomes 0x10. */
void CWarShipMixin::Slot3(uint32_t unusedA, uint32_t id, uint32_t unusedC)
{
    (void)unusedA;
    (void)unusedC;
    CVehicle *owner = OwnerOf(this);
    owner->TurnTowardObject(static_cast<int>(id));
    owner->SetGfxJob(1);
    const uint32_t sum = static_cast<uint32_t>(owner->turnDistance) + static_cast<uint32_t>(owner->gfxFrameCount);
    owner->currentTask = EntityTaskType::Work;
    owner->RegisterForLogicUpdate(sum);
}

}

/* the hook entries (the thunks keep the binary's stack cleanup, see CWarShipMixin.hpp) */
uint32_t CC_THISCALL S4R_CWarShipMixin_Slot1(game::simulation::CWarShipMixin *self, uint32_t unusedA)
{
    const uint32_t result = self->Slot1(unusedA);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
    return result;
}

uint32_t CC_THISCALL S4R_CWarShipMixin_Slot2(game::simulation::CWarShipMixin *self, uint32_t unusedA)
{
    const uint32_t result = self->Slot2(unusedA);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
    return result;
}

void CC_THISCALL S4R_CWarShipMixin_Slot3(game::simulation::CWarShipMixin *self, uint32_t unusedA, uint32_t id, uint32_t unusedC)
{
    self->Slot3(unusedA, id, unusedC);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0xC of this function */
}

/* 0x46D560 (thiscall, one stack argument, not read; ret 4): virtual slot 4, see CWarShipMixin.hpp. The original is
   `add ecx, 0xFFFFFF58` (that is -0xA8, the owner offset) and then calls CVehicle::StepRecordRing (0x46A420), so the step
   runs on the owner (this-0xA8), as in Slots 1 to 3. (The first rebuild used -0x58: a misread of the immediate.) */
void game::simulation::CWarShipMixin::Slot4(uint32_t unusedA)
{
    (void)unusedA;
    OwnerOf(this)->StepRecordRing();
}

void CC_THISCALL S4R_CWarShipMixin_Slot4(game::simulation::CWarShipMixin *self, uint32_t unusedA)
{
    self->Slot4(unusedA);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
}

namespace game::simulation {

uint32_t CWarShipMixin::VirtualSlot1(ObjectBase *settler) { return Slot1(static_cast<uint32_t>(reinterpret_cast<uintptr_t>(settler))); }
uint32_t CWarShipMixin::VirtualSlot2(ObjectBase *settler) { return Slot2(static_cast<uint32_t>(reinterpret_cast<uintptr_t>(settler))); }
uint32_t CWarShipMixin::VirtualSlot3(ObjectBase *settler, uint32_t targetId, uint32_t engageMode)
{
    Slot3(static_cast<uint32_t>(reinterpret_cast<uintptr_t>(settler)), targetId, engageMode);
    return 0;
}
void CWarShipMixin::VirtualSlot4(ObjectBase *settler) { Slot4(static_cast<uint32_t>(reinterpret_cast<uintptr_t>(settler))); }

} /* namespace game::simulation */
