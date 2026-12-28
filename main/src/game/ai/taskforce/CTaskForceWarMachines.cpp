/**
 * @file CTaskForceWarMachines.cpp
 * @brief CTaskForceWarMachines (namespace game::ai::taskforce): the war machines task force
 * @details
 *   IsAddEntityOk (0x5176D0, thiscall, one argument, vtable 0x5F7708 slot 9): for kind 8 with memberCount (+0x0C) below 1 it
 *   returns true; kind 8 at the limit logs the limit string and returns false; any other kind logs the "not a war machine"
 *   string through 0x508FA0 and returns false.
 *   ScalarDtor (0x515300, vtable 0x5F7708 slot 2) runs the shared body (0x50CB70) and frees the object when flags & 1 is set.
 *   RunStates (0x517830, vtable 0x5F7708 slot 10): the state machine by subState, up to ten steps. It derives from CAITaskForce
 *   (the target queue is at +0x54), and it calls CAITaskForceDerived::PostFlagAtTarget, HeadCell and SubStep.
 *   Not reached by the test maps.
 */
#include "s4.h"
#include "game/ai/CAIMain.hpp"
#include "game/ai/taskforce/CTaskForceWarMachines.hpp"
#include "game/ai/AIObjectTable.hpp"
#include "game/ai/AIConstants.hpp"
#include "game/ai/taskforce/CAITaskForce.hpp"
#include "game/ai/taskforce/CAITaskForceEx.hpp"
#include "game/ai/taskforce/CAITaskForceSquad.hpp"
#include "game/ai/AILog.hpp"

namespace game::ai::taskforce {

/* the game's printf-style log (0x508FA0, cdecl, format and arguments) */
/* the member value of a member id (0x508960, cdecl, one argument) */
/* clears the target queue (0x515C30, thiscall, no arguments) */
/* pops the first target (0x515C40, thiscall, no arguments) */

/* 0x5176D0 (thiscall, one stack argument, ret 4): the kind must be AI_TF_WAR_MACHINE_KIND and the member count must be
   below the limit. The log texts are the game's own strings at 0x660374 and 0x6603BC. */
bool CTaskForceWarMachines::IsAddEntityOk(uint32_t entity) {
    if (S4R_AIObjectTable_KindNibble(entity) == AI_TF_WAR_MACHINE_KIND) {
        if (childCount < AI_TF_WAR_MACHINE_LIMIT) {
            return true;
        }
        S4R_AILog("CTaskForceWarMachines::IsAddEntityOk(): Entity limit reached!");
        return false;
    }
    S4R_AILog("CTaskForceWarMachines::IsAddEntityOk(): Entity %i is not a war machine!", entity);
    return false;
}

/* 0x515300 (thiscall, ret 4): the shared destructor body of the task-force scalar destructors (0x50CB70), on this object;
   the original wrapper does the same: the body, then the free when flags & 1. */
CTaskForceWarMachines *CTaskForceWarMachines::ScalarDtor(uint32_t flags) {
    S4R_CAITaskForceEx_ScalarDtor(this, flags);
    return this;
}

/* 0x517830 (thiscall, ret 0), vtable slot 10. Verified by reading the disassembly against the case table (0x517934 and
   0x517920): states 0x00 and 0x64 return; 0x65 returns when there is no child or the member value is at least 0x40 (signed),
   else subState = 0x67 and the loop goes on; 0x66 calls the route, then 0x517720(0), stateCountdown = 0x20, subState = 0x65 and returns;
   0x67 with target[0] == position50 calls 0x517720(1) and the queue clear, then subState = resumeSubState; otherwise the queue pops,
   and while target[0] is empty, 0x5177D0 and the route run; a target left at any point ends the function with 0x517720(0);
   an empty queue after the route moves subState = resumeSubState. Every other state, and the states above 0x67, take the default. */
void CTaskForceWarMachines::RunStates() {
    stateCountdown = 8;
    for (int step = 0; step < 10; ++step) {
        switch (subState) {
        case 0x00:
        case AI_TF_WM_SUB_RESUME:
            return;
        case AI_TF_WM_SUB_CHECK: {
            if (childHead == nullptr) {
                return;
            }
            const uint32_t value = game::ai::taskforce::CAITaskForceSquad::MemberValue(childHead->id);
            if (static_cast<int32_t>(value) >= 0x40) {
                return;
            }
            subState = AI_TF_WM_SUB_WAIT;
            continue;
        }
        case AI_TF_WM_SUB_ROUTE:
            this->Route();
            S4R_CAITaskForceDerived_PostFlagAtTarget_517720(this, 0);
            stateCountdown = 0x20;
            subState = AI_TF_WM_SUB_CHECK;
            return;
        case AI_TF_WM_SUB_WAIT:
            if (target[0] == position50) {
                S4R_CAITaskForceDerived_PostFlagAtTarget_517720(this, 1);
                S4R_CAITaskForceDerived_ClearTargets_515C30(this);
                subState = resumeSubState;
                continue;
            }
            S4R_CAITaskForceEx_PopTarget(this);
            if (target[0] >= 0) {
                S4R_CAITaskForceDerived_PostFlagAtTarget_517720(this, 0);
                return;
            }
            S4R_CAITaskForceDerived_SubStep_5177D0(this);
            this->Route();
            if (target[0] >= 0) {
                S4R_CAITaskForceDerived_PostFlagAtTarget_517720(this, 0);
                return;
            }
            subState = resumeSubState;
            continue;
        default: {
            const uint8_t old = state;
            subState = 0;
            resumeSubState = 0;
            if (old != 1) {
                state = 1;
                stateStamp = game::ai::CAIMain::GameTick();
            }
            return;
        }
        }
    }
}

} /* namespace game::ai::taskforce */

bool CC_THISCALL S4R_CTaskForceWarMachines_IsAddEntityOk_5176D0(game::ai::taskforce::CTaskForceWarMachines *self, uint32_t entity) {
    bool r = self->IsAddEntityOk(entity);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
    return r;
}

game::ai::taskforce::CTaskForceWarMachines *CC_THISCALL S4R_CTaskForceWarMachines_ScalarDtor_515300(game::ai::taskforce::CTaskForceWarMachines *self, uint32_t flags) {
    game::ai::taskforce::CTaskForceWarMachines *r = self->ScalarDtor(flags);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
    return r;
}

void CC_THISCALL S4R_CTaskForceWarMachines_RunStates_517830(game::ai::taskforce::CTaskForceWarMachines *self) {
    self->RunStates();
    /* not a tail call: keeps the ret 0 of this slot visible to tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
}
