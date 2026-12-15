/* game/ai/taskforce/CAITaskForceShamans.cpp - CAITaskForceShamans (see CAITaskForceShamans.hpp). */
#include "s4.h"
#include "game/ai/taskforce/CAITaskForceShamans.hpp"

namespace game::ai::taskforce {

/* Not rebuilt yet, called by address (as TimedRetarget does for its callees). What they do is not analysed; the
   step only uses their results as described here:
   0x5086A0 (cdecl, (id, objectId), ret 0): the result is not used.
   0x508390 (cdecl, (id), ret 0): returns the dword at +0x14 of the object of the id; the step tests its bit 0x8000.
   0x5087D0 (cdecl, (id), ret 0; returns a bool): true when the object of the id has kind byte +0x0A == 1, the type word
            +0x0C == 0x36 and the counter at +0x6C of the object at +0x64 is at most 0 (read from the disassembly).
   0x508800 (cdecl, (id, objectId), ret 0; returns a bool): the result is tested for true.
   0x516260 (thiscall, ret 0): RunSubState, the state machine of the family (see CAITaskForceSquad). */
#define FUN_005086A0_Message ((void(__cdecl *)(uint32_t, int32_t))0x005086A0)
#define FUN_00508390_Dword ((uint32_t(__cdecl *)(uint32_t))0x00508390)
#define FUN_005087D0_Check ((uint8_t(__cdecl *)(uint32_t))0x005087D0)
#define FUN_00508800_Check ((uint8_t(__cdecl *)(uint32_t, int32_t))0x00508800)
#define FUN_00516260_RunSubState ((void(CC_THISCALL *)(void *))0x00516260)

/* byte35 values (the state step) */
#define AI_TF_SHAMANS_STEP_A 0x6B
#define AI_TF_SHAMANS_STEP_B 0x6C
#define AI_TF_SHAMANS_STEP_C 0x6F
#define AI_TF_SHAMANS_STEP_D 0x70

/* the state numbers the steps set */
#define AI_TF_SHAMANS_STATE_A 9
#define AI_TF_SHAMANS_STATE_B 8
#define AI_TF_SHAMANS_STATE_C 0xA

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
            FUN_005086A0_Message(*reinterpret_cast<uint16_t *>(node), static_cast<int32_t>(objectId));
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
            if ((FUN_00508390_Dword(*reinterpret_cast<uint16_t *>(node)) & 0x8000) == 0) {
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
            if (FUN_005087D0_Check(*reinterpret_cast<uint16_t *>(node)) == 0) {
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
            if (FUN_00508800_Check(*reinterpret_cast<uint16_t *>(node), static_cast<int32_t>(objectId)) == 0) {
                return;
            }
        }
        byte35 = 0x6F;
        return;
    }
    default:
        /* 0x6D, 0x6E and the rest: 0x517BDF calls RunSubState */
        FUN_00516260_RunSubState(this);
        return;
    }
}

} /* namespace game::ai::taskforce */

void CC_THISCALL S4R_CAITaskForceShamans_StepState_517AB0(game::ai::taskforce::CAITaskForceShamans *self) {
    self->StepState();
    /* not a tail call: a jump at the end would hide this slot's ret 0 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
}
