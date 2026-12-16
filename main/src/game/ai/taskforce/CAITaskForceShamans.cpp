/* game/ai/taskforce/CAITaskForceShamans.cpp - CAITaskForceShamans (see CAITaskForceShamans.hpp). */
#include "s4.h"
#include "game/ai/taskforce/CAITaskForceEx.hpp"
#include "game/ai/taskforce/CAITaskForceShamans.hpp"
#include "game/CEntityEvent.hpp"
#include "game/CObjectList.hpp"
#include "game/EntityConstants.hpp"
#include "game/CObjectList.hpp"
#include "game/objects/CSettler.hpp"
#include "game/objects/ObjectKind.hpp"
#include "game/roles/settlers/CShamanRole.hpp"
#include "game/ai/AIObjectTable.hpp"
#include "game/ai/taskforce/CAITaskForceSquad.hpp"

namespace game::ai::taskforce {

/* Not rebuilt yet, called by address (as TimedRetarget does for its callees). What it does is not analysed:
   0x516260 (thiscall, ret 0): RunSubState, the state machine of the family (see CAITaskForceSquad). */

/* the original's __RTDynamicCast import (0x5B03B0) and its type descriptors: the object table entry is cast from IEntity to
   IAnimatedEntity */
#define SHAMANS_RTDYNAMICCAST ((void *(CC_CDECL *)(void *, long, const void *, const void *, int))0x005B03B0)
#define SHAMANS_TD_IENTITY ((const void *)0x00626AD8)
#define SHAMANS_TD_IANIMATEDENTITY ((const void *)0x00626AF0)
/* the vtable slot that takes a CEntityEvent (IAnimatedEntity, the slot 0x50 of the original) */
#define SHAMANS_ENTITY_EVENT_SLOT 20
/* the word at +0x0C of the animated-entity part, the kind word of the object (the same offset as ObjectBase::word0C) */
#define SHAMANS_ANIMATED_KIND_OFF 0x0C

/* byte35 values (the state step) */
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
    void *animated = SHAMANS_RTDYNAMICCAST(obj, 0, SHAMANS_TD_IENTITY, SHAMANS_TD_IANIMATEDENTITY, 0);
    if (animated == nullptr) {
        return;
    }
    game::simulation::CEntityEvent event{};
    event.vtbl = reinterpret_cast<void *>(ENTITY_EVENT_VTBL);
    event.event = 0x1C;
    event.type = 0;
    event.data0 = data0;
    event.data1 = 0;
    event.data2 = 0;
    void **vtbl = *reinterpret_cast<void ***>(animated);
    ((void(CC_THISCALL *)(void *, game::simulation::CEntityEvent *))vtbl[SHAMANS_ENTITY_EVENT_SLOT])(animated, &event);
}

/* 0x508800 (cdecl, (id, data0), returns a bool): the same cast as SendEvent1C; when the object is an animated entity whose
   kind word (+0x0C) is 0x36, the event 3 with data0 goes to its slot 20 and the result is true, else false. */
bool CAITaskForceShamans::SendEvent3IfKind36(uint32_t id, int32_t data0) {
    void *obj = game::simulation::CObjectList::Instance()[id];
    void *animated = SHAMANS_RTDYNAMICCAST(obj, 0, SHAMANS_TD_IENTITY, SHAMANS_TD_IANIMATEDENTITY, 0);
    if (animated == nullptr) {
        return false;
    }
    if (*reinterpret_cast<const uint16_t *>(static_cast<const uint8_t *>(animated) + SHAMANS_ANIMATED_KIND_OFF) != 0x36) {
        return false;
    }
    game::simulation::CEntityEvent event{};
    event.vtbl = reinterpret_cast<void *>(ENTITY_EVENT_VTBL);
    event.event = 3;
    event.type = 0;
    event.data0 = data0;
    event.data1 = 0;
    event.data2 = 0;
    void **vtbl = *reinterpret_cast<void ***>(animated);
    ((void(CC_THISCALL *)(void *, game::simulation::CEntityEvent *))vtbl[SHAMANS_ENTITY_EVENT_SLOT])(animated, &event);
    return true;
}

/* 0x5087D0 (cdecl, (id), ret 0; returns a bool): the object of the id must be a settler (kind 1) whose type word (+0x0C) is
   0x36; then its role's goal state (CShamanRole::goalState, -1 when there is no goal) must be at most 0. The role is read
   without a null check, as the original does. */
bool CAITaskForceShamans::IsShamanGoalStateAtMostZero(uint32_t id) {
    game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[id];
    if (obj == nullptr || static_cast<uint8_t>(obj->kind) != static_cast<uint8_t>(game::simulation::ObjectKind::Settler) ||
        obj->word0C != 0x36) {
        return false;
    }
    const auto *settler = reinterpret_cast<const game::simulation::CSettler *>(obj);
    const auto *role = reinterpret_cast<const game::roles::settlers::CShamanRole *>(settler->role);
    return role->goalState <= 0;
}

/* 0x517AB0 (vtable slot 10, thiscall, ret 0): the shaman step. byte34 is set to 8 first. The values 0x6D, 0x6E and every
   value outside 0x6B..0x70 go to RunSubState (0x516260). */
void CAITaskForceShamans::StepState() {
    byte34 = 8;
    const uint8_t mode = byte35;
    switch (mode) {
    case AI_TF_SHAMANS_STEP_A: {
        /* 0x517AD2: the members get a message with objectId; then byte35 = 0x6C and the state becomes 9 */
        if (childHead == nullptr || static_cast<int32_t>(objectId) <= 0) {
            return;
        }
        for (uint8_t *node = childHead; node != nullptr; node = *reinterpret_cast<uint8_t **>(node + AI_TF_CHILD_NEXT_OFF)) {
            SendEvent1C(*reinterpret_cast<uint16_t *>(node), static_cast<int32_t>(objectId));
        }
        byte35 = 0x6C;
        byte36 = 0;
        SetState(AI_TF_SHAMANS_STATE_A);
        return;
    }
    case AI_TF_SHAMANS_STEP_B: {
        /* 0x517B26: every member's dword must have bit 0x8000; then the state becomes 8 */
        if (childHead == nullptr || static_cast<int32_t>(objectId) <= 0) {
            return;
        }
        for (uint8_t *node = childHead; node != nullptr; node = *reinterpret_cast<uint8_t **>(node + AI_TF_CHILD_NEXT_OFF)) {
            if ((game::ai::ObjectField14(*reinterpret_cast<uint16_t *>(node)) & 0x8000) == 0) {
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
        for (uint8_t *node = childHead; node != nullptr; node = *reinterpret_cast<uint8_t **>(node + AI_TF_CHILD_NEXT_OFF)) {
            if (!IsShamanGoalStateAtMostZero(*reinterpret_cast<uint16_t *>(node))) {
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
        /* 0x517BB3: every member must pass 0x508800 (with objectId); then byte35 = 0x6F */
        if (childHead == nullptr) {
            return;
        }
        for (uint8_t *node = childHead; node != nullptr; node = *reinterpret_cast<uint8_t **>(node + AI_TF_CHILD_NEXT_OFF)) {
            if (!SendEvent3IfKind36(*reinterpret_cast<uint16_t *>(node), static_cast<int32_t>(objectId))) {
                return;
            }
        }
        byte35 = 0x6F;
        return;
    }
    default:
        /* 0x6D, 0x6E and the rest: 0x517BDF calls RunSubState */
        S4R_CAITaskForceSquad_RunSubState(reinterpret_cast<game::ai::taskforce::CAITaskForceSquad *>(this));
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
