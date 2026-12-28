/**
 * @file CAITaskForceShamans.cpp
 * @brief CAITaskForceShamans (namespace game::ai::taskforce): the shamans task force
 * @details
 *   ScalarDtor (0x515390, vtable 0x5F766C slot 2) runs the shared body (0x50CB70).
 *   StepState (0x517AB0, vtable slot 10 of 0x5F766C, thiscall, ret 0): stateCountdown = 8, then a switch on subState over 0x6B..0x70.
 *   0x6B sends a message to each member (SendEvent1C), sets subState = 0x6C and SetState(9). 0x6C requires bit 0x8000 of each
 *   member's ObjectField14 (0x508390), then SetState(8). 0x6F requires IsShamanGoalStateAtMostZero on every member, then SetState(0xA).
 *   0x70 requires SendEvent3IfKind36 on every member, then subState = 0x6F. 0x6D, 0x6E and the rest call RunSubState (0x516260) by address.
 *   SendEvent1C (0x5086A0, cdecl, (id, data0), ret 0) and SendEvent3IfKind36 (0x508800, cdecl, (id, data0), returns bool): the object
 *   table entry is cast to IAnimatedEntity (__RTDynamicCast 0x5B03B0; IEntity descriptor 0x626AD8, IAnimatedEntity 0x626AF0); a
 *   CEntityEvent (vtable 0x5C2524) with event 0x1C, or 3 for 0x508800, goes to vtable slot 20. 0x508800 also requires the kind word
 *   +0x0C of the animated part to be 0x36.
 *   IsShamanGoalStateAtMostZero (0x5087D0, cdecl, (id), returns bool): the object must be a settler (ObjectKind::Settler, +0x0A) with
 *   type word 0x36 (+0x0C); its shaman role (CSettler::role at +0x64, a CShamanRole) must have goalState (+0x6C) at most 0.
 *   The class derives from CAITaskForce, not CAITaskForceDerived (its slot 10 is 0x517AB0).
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "game/RttiTypes.hpp"
#include "game/ai/taskforce/CAITaskForceEx.hpp"
#include "game/ai/taskforce/CAITaskForceShamans.hpp"
#include "game/tasks/CEntityEvent.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/EntityConstants.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/objects/CSettler.hpp"
#include "game/objects/ObjectKind.hpp"
#include "game/roles/settlers/CShamanRole.hpp"
#include "game/ai/AIObjectTable.hpp"
#include "game/ai/taskforce/CAITaskForceSquad.hpp"

using game::simulation::SettlerKind;

using game::simulation::ObjectFlags;

namespace game::ai::taskforce {

/* Not rebuilt yet, called by address (as TimedRetarget does for its callees). What it does is not analysed:
   0x516260 (thiscall, ret 0): RunSubState, the state machine of the family (see CAITaskForceSquad). */

/* the original's __RTDynamicCast import (0x5B03B0) and its type descriptors: the object table entry is cast from IEntity to
   IAnimatedEntity */
#define SHAMANS_RTDYNAMICCAST msvc6::RTDynamicCast
static inline const void * ShamansTdIanimatedentity() { return reinterpret_cast<const void *>(EXE_ADDRESS(0x00626AF0)); }
/* the vtable slot that takes a CEntityEvent (IAnimatedEntity, the slot 0x50 of the original) */
#define SHAMANS_ENTITY_EVENT_SLOT 20
/* the word at +0x0C of the animated-entity part, the kind word of the object (the same offset as ObjectBase::word0C) */
#define SHAMANS_ANIMATED_KIND_OFF 0x0C

/* subState values (the state step) */
#define AI_TF_SHAMANS_STEP_A 0x6B
#define AI_TF_SHAMANS_STEP_B 0x6C
#define AI_TF_SHAMANS_STEP_C 0x6F
#define AI_TF_SHAMANS_STEP_D 0x70

/* the state numbers the steps set */
#define AI_TF_SHAMANS_STATE_A 9
#define AI_TF_SHAMANS_STATE_B 8
#define AI_TF_SHAMANS_STATE_C 0xA

/* 0x5086A0 (cdecl, (id, data0), ret 0): the entry of the object table for the id, cast to IAnimatedEntity; when it is not
   null, the event 0x1C with type 0 and data0 goes to its vtable slot 20. The other data words are 0. */
void CAITaskForceShamans::SendEvent1C(uint32_t id, int32_t data0) {
    void *obj = game::simulation::CObjectList::Instance()[id];
    void *animated = SHAMANS_RTDYNAMICCAST(obj, 0, game::RttiTypes::IEntity(), ShamansTdIanimatedentity(), 0);
    if (animated == nullptr) {
        return;
    }
    game::tasks::CEntityEvent event{};
    event.vtbl = reinterpret_cast<void *>(ENTITY_EVENT_VTBL);
    event.event = 0x1C;
    event.type = 0;
    event.data0 = data0;
    event.data1 = 0;
    event.data2 = 0;
    void **vtbl = *reinterpret_cast<void ***>(animated);
    ((void(CC_THISCALL *)(void *, game::tasks::CEntityEvent *))vtbl[SHAMANS_ENTITY_EVENT_SLOT])(animated, &event);
}

/* 0x508800 (cdecl, (id, data0), returns a bool): the same cast as SendEvent1C; when the object is an animated entity whose
   kind word (+0x0C) is 0x36, the event 3 with data0 goes to its slot 20 and the result is true, else false. */
bool CAITaskForceShamans::SendEvent3IfKind36(uint32_t id, int32_t data0) {
    void *obj = game::simulation::CObjectList::Instance()[id];
    void *animated = SHAMANS_RTDYNAMICCAST(obj, 0, game::RttiTypes::IEntity(), ShamansTdIanimatedentity(), 0);
    if (animated == nullptr) {
        return false;
    }
    if (*reinterpret_cast<const uint16_t *>(static_cast<const uint8_t *>(animated) + SHAMANS_ANIMATED_KIND_OFF) != 0x36) {
        return false;
    }
    game::tasks::CEntityEvent event{};
    event.vtbl = reinterpret_cast<void *>(ENTITY_EVENT_VTBL);
    event.event = 3;
    event.type = 0;
    event.data0 = data0;
    event.data1 = 0;
    event.data2 = 0;
    void **vtbl = *reinterpret_cast<void ***>(animated);
    ((void(CC_THISCALL *)(void *, game::tasks::CEntityEvent *))vtbl[SHAMANS_ENTITY_EVENT_SLOT])(animated, &event);
    return true;
}

/* 0x5087D0 (cdecl, (id), ret 0; returns a bool): the object of the id must be a settler (kind 1) whose type word (+0x0C) is
   0x36; then its role's goal state (CShamanRole::goalState, -1 when there is no goal) must be at most 0. The role is read
   without a null check, as the original does. */
bool CAITaskForceShamans::IsShamanGoalStateAtMostZero(uint32_t id) {
    game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[id];
    if (obj == nullptr || obj->kind != game::simulation::ObjectKind::Settler ||
        obj->settlerKind != SettlerKind::Shaman) {
        return false;
    }
    const auto *settler = reinterpret_cast<const game::simulation::CSettler *>(obj);
    const auto *role = reinterpret_cast<const game::roles::settlers::CShamanRole *>(settler->role);
    return role->goalState <= 0;
}

/* 0x517AB0 (vtable slot 10, thiscall, ret 0): the shaman step. stateCountdown is set to 8 first. The values 0x6D, 0x6E and every
   value outside 0x6B..0x70 go to RunSubState (0x516260). */
void CAITaskForceShamans::StepState() {
    stateCountdown = 8;
    const uint8_t mode = subState;
    switch (mode) {
    case AI_TF_SHAMANS_STEP_A: {
        /* 0x517AD2: the members get a message with objectId; then subState = 0x6C and the state becomes 9 */
        if (childHead == nullptr || static_cast<int32_t>(objectId) <= 0) {
            return;
        }
        for (CAITaskForceMember *node = childHead; node != nullptr; node = node->next) {
            SendEvent1C(node->id, static_cast<int32_t>(objectId));
        }
        subState = 0x6C;
        resumeSubState = 0;
        SetState(AI_TF_SHAMANS_STATE_A);
        return;
    }
    case AI_TF_SHAMANS_STEP_B: {
        /* 0x517B26: every member's dword must have bit 0x8000; then the state becomes 8 */
        if (childHead == nullptr || static_cast<int32_t>(objectId) <= 0) {
            return;
        }
        for (CAITaskForceMember *node = childHead; node != nullptr; node = node->next) {
            if (game::simulation::CObjectList::Instance()[node->id]->HasNoFlag(ObjectFlags::Held)) {
                return;
            }
        }
        SetState(AI_TF_SHAMANS_STATE_B);
        return;
    }
    case AI_TF_SHAMANS_STEP_C: {
        /* 0x517B72: every member must pass 0x5087D0; then the state becomes 0xA */
        if (childHead == nullptr) {
            return;
        }
        bool all = true;
        for (CAITaskForceMember *node = childHead; node != nullptr; node = node->next) {
            if (!IsShamanGoalStateAtMostZero(node->id)) {
                all = false;
            }
        }
        if (!all) {
            return;
        }
        SetState(AI_TF_SHAMANS_STATE_C);
        return;
    }
    case AI_TF_SHAMANS_STEP_D: {
        /* 0x517BB3: every member must pass 0x508800 (with objectId); then subState = 0x6F */
        if (childHead == nullptr) {
            return;
        }
        for (CAITaskForceMember *node = childHead; node != nullptr; node = node->next) {
            if (!SendEvent3IfKind36(node->id, static_cast<int32_t>(objectId))) {
                return;
            }
        }
        subState = 0x6F;
        return;
    }
    default:
        /* 0x6D, 0x6E and the rest: 0x517BDF calls RunSubState */
        reinterpret_cast<game::ai::taskforce::CAITaskForceSquad *>(this)->RunSubState();
        return;
    }
}

} /* namespace game::ai::taskforce */

void CC_THISCALL S4R_CAITaskForceShamans_StepState_517AB0(game::ai::taskforce::CAITaskForceShamans *self) {
    self->StepState();
    /* not a tail call: a jump at the end would hide this slot's ret 0 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
}

void CC_CDECL S4R_CAITaskForceShamans_SendEvent1C_5086A0(uint32_t id, int32_t data0) {
    game::ai::taskforce::CAITaskForceShamans::SendEvent1C(id, data0);
    /* not a tail call: a jump at the end would hide this function's ret 0 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
}

uint8_t CC_CDECL S4R_CAITaskForceShamans_SendEvent3IfKind36_508800(uint32_t id, int32_t data0) {
    const bool sent = game::ai::taskforce::CAITaskForceShamans::SendEvent3IfKind36(id, data0);
    __asm__ __volatile__("" ::: "memory");
    return sent ? 1 : 0;
}

uint8_t CC_CDECL S4R_CAITaskForceShamans_IsShamanGoalStateAtMostZero_5087D0(uint32_t id) {
    const bool r = game::ai::taskforce::CAITaskForceShamans::IsShamanGoalStateAtMostZero(id);
    __asm__ __volatile__("" ::: "memory");
    return r ? 1 : 0;
}

namespace game::ai::taskforce {

/* 0x515390 (thiscall, ret 4), vtable slot 2: the shared task-force destructor body (CAITaskForceEx). */
CAITaskForce *CAITaskForceShamans::ScalarDtor(uint32_t flags) {
    return S4R_CAITaskForceEx_ScalarDtor(this, flags);
}

} /* namespace game::ai::taskforce */


game::ai::taskforce::CAITaskForce *CC_THISCALL S4R_CAITaskForceShamans_ScalarDtor_515390(game::ai::taskforce::CAITaskForce *self, uint32_t flags) {
    game::ai::taskforce::CAITaskForceShamans *obj = static_cast<game::ai::taskforce::CAITaskForceShamans *>(self);
    game::ai::taskforce::CAITaskForce *r = obj->ScalarDtor(flags);
    /* not a tail call: keeps the ret 4 of this slot visible to tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
    return r;
}
