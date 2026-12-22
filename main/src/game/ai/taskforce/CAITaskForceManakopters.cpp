/**
 * @file CAITaskForceManakopters.cpp
 * @brief CAITaskForceManakopters (namespace game::ai::taskforce): the manakopters task force
 * @details
 *   ScalarDtor (0x5153C0, vtable 0x5F7638 slot 2) runs the shared body (0x50CB70).
 *   AssignKindManakopters (0x517E20, vtable slot 8 of 0x5F7638, thiscall, three arguments, ret 0xC, returns bool): the AssignKind
 *   prologue (SetObjectFlags, slot 11 with -1, byte35 and byte36 cleared, SetState(1)), then by kind (0..12): 0 returns true;
 *   1 sets flag 0x2000, calls slot 11 with the id, byte35 0x6D, SetState(8); 11 and 12 set byte35 0x6E and SetState(1) or SetState(0xA);
 *   other kinds return false.
 *   StepState (0x517D60, vtable slot 10 of 0x5F7638, thiscall, ret 0): byte34 = 8, then byte35 selects a step. 0x67 checks the first
 *   member's flying entity (IsReadyOf) and on not-ready clears byte35 and byte36 and calls SetState(1). 0x6D sends each member to
 *   position50 (SetTargetOf) when objectId > 0 and sets byte35 = 0x67. 0x6E makes each member unload its passengers (UnloadPassengersOf)
 *   and clears byte35.
 *   Static helpers (cdecl, hooked): UnloadPassengersOf (0x508730), SetTargetOf (0x508750), IsReadyOf (0x508780).
 *   position50 moved to the base CAITaskForce (the base is now 0x54 bytes). The class derives from CAITaskForce, not CAITaskForceDerived.
 */
#include "s4.h"
#include "game/ai/taskforce/CAITaskForceEx.hpp"
#include "game/ai/taskforce/CAITaskForceManakopters.hpp"
#include "game/simulation/ObjectIds.hpp"
#include "game/objects/IFlyingEntity.hpp"

namespace game::ai::taskforce {

/* SetTarget of the flying entity (0x46EC00, thiscall, two stack arguments (x, y), ret 8; not rebuilt): sets flag 0x0001, the target
   words at +0x4C and +0x4E, then the object manager (0x470C70). */
#define FUN_0046EC00_SetTarget ((void(CC_THISCALL *)(void *, int32_t, int32_t))0x0046EC00)

/* 0x517E20 (vtable slot 8, thiscall, three stack arguments, ret 0xC; returns a bool): the manakopter kind assignment. */
uint8_t CAITaskForceManakopters::AssignKindManakopters(uint32_t kind, uint32_t id, uint32_t bits) {
    SetObjectFlags(kind, id, bits);
    using SlotFn = void(CC_THISCALL *)(void *, int32_t);
    reinterpret_cast<SlotFn>(VFUNC(this, 11))(this, -1);
    byte35 = 0;
    byte36 = 0;
    SetState(1);
    byte34 = 0;
    if (kind > 12) {
        return 0;
    }
    switch (kind) {
    case 0:
        return 1;
    case 1:
        SetFlag2000();
        reinterpret_cast<SlotFn>(VFUNC(this, 11))(this, static_cast<int32_t>(id));
        byte35 = 0x6D;
        byte36 = 0;
        SetState(8);
        return 1;
    case 11:
        byte35 = 0x6E;
        byte36 = 0;
        SetState(1);
        return 1;
    case 12:
        byte35 = 0x6E;
        byte36 = 0;
        SetState(0xA);
        return 1;
    default:
        return 0;
    }
}

/* 0x517D60 (vtable slot 10, thiscall, no arguments, ret 0): the step of the task force, by byte35 (see the header). */
void CAITaskForceManakopters::StepState() {
    byte34 = 8;
    const uint8_t mode = byte35;
    if (mode == 0x67) {
        CAITaskForceMember *first = childHead;
        if (first == nullptr) {
            return;
        }
        if (IsReadyOf(first->id)) {
            return;
        }
        byte35 = 0;
        byte36 = 0;
        SetState(1);
        return;
    }
    if (mode == 0x6D) {
        if (childHead == nullptr || static_cast<int32_t>(objectId) <= 0) {
            return;
        }
        for (CAITaskForceMember *node = childHead; node != nullptr; node = node->next) {
            const uint32_t id = node->id;
            const int32_t x = position50 & 0xFFFF;
            const int32_t y = position50 >> 16;
            SetTargetOf(id, x, y);
        }
        byte35 = 0x67;
        return;
    }
    if (mode == 0x6E) {
        if (childHead == nullptr) {
            return;
        }
        for (CAITaskForceMember *node = childHead; node != nullptr; node = node->next) {
            UnloadPassengersOf(node->id);
        }
        byte35 = 0;
    }
}

/* 0x508730 (cdecl, one argument, ret 0): the flying entity of the id unloads its passengers. */
void CAITaskForceManakopters::UnloadPassengersOf(uint32_t id) {
    game::simulation::ObjectBase *obj = game::simulation::FlyingEntityOfId(static_cast<int>(id));
    if (obj != nullptr) {
        reinterpret_cast<game::simulation::IFlyingEntity *>(obj)->UnloadPassengers();
    }
}

/* 0x508750 (cdecl, three arguments, ret 0): the flying entity of the id is sent to (x, y). */
void CAITaskForceManakopters::SetTargetOf(uint32_t id, int32_t x, int32_t y) {
    game::simulation::ObjectBase *obj = game::simulation::FlyingEntityOfId(static_cast<int>(id));
    if (obj != nullptr) {
        FUN_0046EC00_SetTarget(obj, x, y);
    }
}

/* 0x508780 (cdecl, one argument, ret 0; returns a bool): the flying entity of the id exists and its flags have bit 0x0001. */
bool CAITaskForceManakopters::IsReadyOf(uint32_t id) {
    game::simulation::ObjectBase *obj = game::simulation::FlyingEntityOfId(static_cast<int>(id));
    if (obj == nullptr) {
        return false;
    }
    return (reinterpret_cast<game::simulation::IFlyingEntity *>(obj)->flags & 1) != 0;
}

} /* namespace game::ai::taskforce */

uint8_t CC_THISCALL S4R_CAITaskForceManakopters_AssignKind_517E20(game::ai::taskforce::CAITaskForceManakopters *self, uint32_t kind, uint32_t id, uint32_t bits) {
    uint8_t r = self->AssignKindManakopters(kind, id, bits);
    /* not a tail call: a jump at the end would hide this slot's ret 0xC from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
    return r;
}

void CC_THISCALL S4R_CAITaskForceManakopters_StepState_517D60(game::ai::taskforce::CAITaskForceManakopters *self) {
    self->StepState();
    /* not a tail call: see above */
    __asm__ __volatile__("" ::: "memory");
}

void CC_CDECL S4R_CAITaskForceManakopters_UnloadPassengersOf_508730(uint32_t id) {
    game::ai::taskforce::CAITaskForceManakopters::UnloadPassengersOf(id);
    __asm__ __volatile__("" ::: "memory");
}

void CC_CDECL S4R_CAITaskForceManakopters_SetTargetOf_508750(uint32_t id, int32_t x, int32_t y) {
    game::ai::taskforce::CAITaskForceManakopters::SetTargetOf(id, x, y);
    __asm__ __volatile__("" ::: "memory");
}

uint8_t CC_CDECL S4R_CAITaskForceManakopters_IsReadyOf_508780(uint32_t id) {
    const bool r = game::ai::taskforce::CAITaskForceManakopters::IsReadyOf(id);
    __asm__ __volatile__("" ::: "memory");
    return r ? 1 : 0;
}

namespace game::ai::taskforce {

/* 0x5153C0 (thiscall, ret 4), vtable slot 2: the shared task-force destructor body (CAITaskForceEx). */
CAITaskForce *CAITaskForceManakopters::ScalarDtor(uint32_t flags) {
    return S4R_CAITaskForceEx_ScalarDtor(this, flags);
}

} /* namespace game::ai::taskforce */


game::ai::taskforce::CAITaskForce *CC_THISCALL S4R_CAITaskForceManakopters_ScalarDtor_5153C0(game::ai::taskforce::CAITaskForce *self, uint32_t flags) {
    game::ai::taskforce::CAITaskForceManakopters *obj = static_cast<game::ai::taskforce::CAITaskForceManakopters *>(self);
    game::ai::taskforce::CAITaskForce *r = obj->ScalarDtor(flags);
    /* not a tail call: keeps the ret 4 of this slot visible to tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
    return r;
}
