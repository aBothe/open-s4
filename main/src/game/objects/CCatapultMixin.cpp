/**
 * @file CCatapultMixin.cpp
 * @brief CCatapultMixin (the catapult's mixin sub-object, see CCatapultMixin.hpp)
 * @details
 *   CCatapultMixin::Slot1 (0x4641E0), Slot2 (0x464190) and Slot3 (0x464210): the mixin's virtual slots 1 to 3.
 *   Each one forwards to the owning vehicle at this-0xB0 (CVehicle::AdvanceWalkResult, TurnTowardObject, SetGfxJob and
 *   MovingEntity::RegisterLogicUpdate, all rebuilt) and to the walker at owner+0x54 (CVehicle::walker, a CWalking).
 *   The walker's virtual slot 3 (0x523EA0, one argument) and slot 4 (0x524700, two arguments) are called by their vtable
 *   index, as the original does.
 */
#include "s4.h"
#include "game/objects/CCatapultMixin.hpp"
#include "game/OwnerNotify.hpp"
#include "game/movement/CWalking.hpp"
#include "game/map/Landscape.hpp"
#include "game/map/MapPosition.hpp"
#include "game/CObjectList.hpp"
#include "game/roles/ISettlerRole.hpp"
#include "game/roles/settlers/CCarrierRole.hpp"
#include "game/roles/settlers/CDonkeyRole.hpp"

namespace game::simulation {

namespace {

/* the mixin sits 0xB0 bytes into the catapult (the constructor 0x463700 stores the mixin vtable at owner+0xB0) */
constexpr uintptr_t kOwnerOffset = 0xB0;

/* the owner vehicle of a mixin */
CVehicle *OwnerOf(CCatapultMixin *self)
{
    return reinterpret_cast<CVehicle *>(reinterpret_cast<uint8_t *>(self) - kOwnerOffset);
}

}

/* 0x4641E0 (thiscall, one stack argument, not read; ret 4): virtual slot 1. The walker's slot 3 gets the owner's packed
   position (+0x18) and returns a result; AdvanceWalkResult gets that result and the flag 0 (the first push of the original
   stays on the stack after the walker call, because the walker's slot 3 pops only its one argument). Then the owner's
   byte +0x64 is returned. */
uint32_t CCatapultMixin::Slot1(uint32_t unusedA)
{
    (void)unusedA;
    CVehicle *owner = OwnerOf(this);
    game::movement::CWalking *w = owner->walker;
    const int walkResult = ((int (CC_THISCALL *)(void *, int))VFUNC(w, 3))(w, static_cast<int>(owner->pos));
    owner->AdvanceWalkResult(static_cast<uint32_t>(walkResult), 0);
    return owner->pad64[0];
}

/* 0x464190 (thiscall, one stack argument, not read; ret 4): virtual slot 2. Inside the map (the owner's y word, read as signed,
   and its x word, both unsigned below the map size at 0x6829A8) the walker's slot 4 gets the position and 0; its result goes to
   AdvanceWalkResult with the flag 0. The byte +0x64 is returned in both cases. */
uint32_t CCatapultMixin::Slot2(uint32_t unusedA)
{
    (void)unusedA;
    CVehicle *owner = OwnerOf(this);
    const int pos = static_cast<int>(owner->pos);
    const game::map::MapPosition position(pos);
    const uint32_t mapSize = static_cast<uint32_t>(game::map::Landscape::Get().Size());
    if (static_cast<uint32_t>(position.Y()) < mapSize && static_cast<uint32_t>(position.X()) < mapSize) {
        game::movement::CWalking *w = owner->walker;
        const int walkResult = ((int (CC_THISCALL *)(void *, int, int))VFUNC(w, 4))(w, pos, 0);
        owner->AdvanceWalkResult(static_cast<uint32_t>(walkResult), 0);
    }
    return owner->pad64[0];
}

/* 0x464210 (thiscall, three stack arguments; ret 0xC): virtual slot 3. The second argument is an object id. The owner turns
   toward it and its graphics job becomes 0x23; then the logic update is registered with the turn distance (+0x65) plus the
   byte +0x69 (read after the two calls, which change it), and the kind byte becomes 0x10. The order of the kind store and the
   registration does not change the values: the kind is not read by the registration. */
void CCatapultMixin::Slot3(uint32_t unusedA, uint32_t id, uint32_t unusedC)
{
    (void)unusedA;
    (void)unusedC;
    CVehicle *owner = OwnerOf(this);
    owner->TurnTowardObject(static_cast<int>(id));
    owner->SetGfxJob(0x23);
    const uint32_t sum = static_cast<uint32_t>(owner->turnDistance) + static_cast<uint32_t>(owner->byte69);
    owner->kindByte = 0x10;
    owner->RegisterLogicUpdate(sum);
}

namespace {

/* the role of a settler object (the role pointer at +0x64) and its role id (the role's virtual slot 18, offset 0x48) */
game::roles::ISettlerRole *RoleOf(const game::simulation::ObjectBase *settler)
{
    return *reinterpret_cast<game::roles::ISettlerRole *const *>(reinterpret_cast<const uint8_t *>(settler) + 0x64);
}

int RoleIdOf(game::roles::ISettlerRole *role)
{
    return ((int (CC_THISCALL *)(void *))VFUNC(role, 18))(role);
}

}

/* 0x464250 (thiscall, one stack argument, not read; ret 4): virtual slot 4. The index word (+0x1C of the mixin, owner+0xCC) is
   read signed; an index above zero takes the object of the shared list (CObjectList). An object of kind 1 with the role id 0x14
   runs the donkey helper 0x449050 (the original, not rebuilt) with the owner's slot 35 result for (1, index). An object of kind 1
   with the role id 1 gets the owner's slot 35 result for (1, the owner's word +8) as its carrier target (the role is re-read
   after the donkey step, as the original does). Then the owner's record ring steps (0x46A420), on every path. */
void CCatapultMixin::Slot4(uint32_t unusedA)
{
    (void)unusedA;
    CVehicle *owner = OwnerOf(this);
    const int32_t index = *reinterpret_cast<const int32_t *>(reinterpret_cast<const uint8_t *>(this) + 0x1C);
    if (index > 0) {
        game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[static_cast<unsigned>(index)];
        if (obj != nullptr && *(reinterpret_cast<const uint8_t *>(obj) + 0xA) == 1) {
            game::roles::ISettlerRole *role = RoleOf(obj);
            if (RoleIdOf(role) == 0x14) {
                const uint32_t result = ((uint32_t (CC_THISCALL *)(void *, int, int))VFUNC(owner, 35))(owner, 1, index);
                static_cast<game::roles::settlers::CDonkeyRole *>(role)->SetTargetPos(result);
            }
            role = RoleOf(obj);
            if (RoleIdOf(role) == 1) {
                const uint16_t word8 = *reinterpret_cast<const uint16_t *>(reinterpret_cast<const uint8_t *>(owner) + 0x08);
                const uint32_t result = ((uint32_t (CC_THISCALL *)(void *, int, int))VFUNC(owner, 35))(owner, 1, word8);
                static_cast<game::roles::settlers::CCarrierRole *>(role)->SetSettlerTarget(static_cast<int>(result));
            }
        }
    }
    owner->StepRecordRing();
}

}

/* the hook entries (the thunks keep the binary's stack cleanup, see CCatapultMixin.hpp) */
uint32_t CC_THISCALL S4R_CCatapultMixin_Slot1(game::simulation::CCatapultMixin *self, uint32_t unusedA)
{
    const uint32_t result = self->Slot1(unusedA);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
    return result;
}

uint32_t CC_THISCALL S4R_CCatapultMixin_Slot2(game::simulation::CCatapultMixin *self, uint32_t unusedA)
{
    const uint32_t result = self->Slot2(unusedA);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
    return result;
}

void CC_THISCALL S4R_CCatapultMixin_Slot3(game::simulation::CCatapultMixin *self, uint32_t unusedA, uint32_t id, uint32_t unusedC)
{
    self->Slot3(unusedA, id, unusedC);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0xC of this function */
}

/* 0x4639E0 (slot 10, thiscall, ret 0): NotifyOwner. The original is a jump to NotifyOwnerObject (0x46E0D0) with ecx unchanged. */
void game::simulation::CCatapultMixin::NotifyOwner()
{
    S4R_NotifyOwnerObject(reinterpret_cast<game::simulation::MovingEntity *>(this));
}

void CC_THISCALL S4R_CCatapultMixin_NotifyOwner(game::simulation::CCatapultMixin *self)
{
    self->NotifyOwner();
    /* not a tail call: a jump at the end would hide this slot's ret 0 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
}

void CC_THISCALL S4R_CCatapultMixin_Slot4(game::simulation::CCatapultMixin *self, uint32_t unusedA)
{
    self->Slot4(unusedA);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
}
