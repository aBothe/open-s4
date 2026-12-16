/* game/ai/taskforce/CTaskForceWarMachines.cpp - CTaskForceWarMachines (see CTaskForceWarMachines.hpp). */
#include "s4.h"
#include "game/ai/taskforce/CTaskForceWarMachines.hpp"
#include "game/ai/AIObjectTable.hpp"
#include "game/ai/AIConstants.hpp"
#include "game/ai/taskforce/CAITaskForce.hpp"
#include "game/ai/taskforce/CAITaskForceEx.hpp"

namespace game::ai::taskforce {

/* the game's printf-style log (0x508FA0, cdecl, format and arguments) */
#define FUN_00508FA0_Log ((int (CC_CDECL *)(const char *fmt, ...))0x00508FA0)
/* the member value of a member id (0x508960, cdecl, one argument) */
#define FUN_00508960_MemberValue ((uint32_t (CC_CDECL *)(uint32_t memberId))0x00508960)
/* the task force flag call (0x517720, thiscall, one stack argument, ret 4) */
#define FUN_00517720_Flag ((void (CC_THISCALL *)(void *self, uint32_t flag))0x00517720)
/* clears the target queue (0x515C30, thiscall, no arguments) */
#define FUN_00515C30_ClearTargets ((void (CC_THISCALL *)(void *self))0x00515C30)
/* pops the first target (0x515C40, thiscall, no arguments) */
#define FUN_00515C40_PopTarget ((void (CC_THISCALL *)(void *self))0x00515C40)
/* the sub-step of the wait state (0x5177D0, thiscall, no arguments) */
#define FUN_005177D0_SubStep ((void (CC_THISCALL *)(void *self))0x005177D0)
/* the route (0x516080, thiscall, no arguments; returns a bool that RunStates does not use) */
#define FUN_00516080_Route ((bool (CC_THISCALL *)(void *self))0x00516080)

/* 0x5176D0 (thiscall, one stack argument, ret 4): the kind must be AI_TF_WAR_MACHINE_KIND and the member count must be
   below the limit. The log texts are the game's own strings at 0x660374 and 0x6603BC. */
bool CTaskForceWarMachines::IsAddEntityOk(uint32_t entity) {
    if (S4R_AIObjectTable_KindNibble(entity) == AI_TF_WAR_MACHINE_KIND) {
        if (childCount < AI_TF_WAR_MACHINE_LIMIT) {
            return true;
        }
        FUN_00508FA0_Log("CTaskForceWarMachines::IsAddEntityOk(): Entity limit reached!");
        return false;
    }
    FUN_00508FA0_Log("CTaskForceWarMachines::IsAddEntityOk(): Entity %i is not a war machine!", entity);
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
   else byte35 = 0x67 and the loop goes on; 0x66 calls the route, then 0x517720(0), byte34 = 0x20, byte35 = 0x65 and returns;
   0x67 with target[0] == position50 calls 0x517720(1) and the queue clear, then byte35 = byte36; otherwise the queue pops,
   and while target[0] is empty, 0x5177D0 and the route run; a target left at any point ends the function with 0x517720(0);
   an empty queue after the route moves byte35 = byte36. Every other state, and the states above 0x67, take the default. */
void CTaskForceWarMachines::RunStates() {
    byte34 = 8;
    for (int step = 0; step < 10; ++step) {
        switch (byte35) {
        case 0x00:
        case AI_TF_WM_SUB_RESUME:
            return;
        case AI_TF_WM_SUB_CHECK: {
            if (childHead == nullptr) {
                return;
            }
            const uint32_t value = FUN_00508960_MemberValue(*reinterpret_cast<const uint16_t *>(childHead));
            if (static_cast<int32_t>(value) >= 0x40) {
                return;
            }
            byte35 = AI_TF_WM_SUB_WAIT;
            continue;
        }
        case AI_TF_WM_SUB_ROUTE:
            FUN_00516080_Route(this);
            FUN_00517720_Flag(this, 0);
            byte34 = 0x20;
            byte35 = AI_TF_WM_SUB_CHECK;
            return;
        case AI_TF_WM_SUB_WAIT:
            if (target[0] == position50) {
                FUN_00517720_Flag(this, 1);
                FUN_00515C30_ClearTargets(this);
                byte35 = byte36;
                continue;
            }
            FUN_00515C40_PopTarget(this);
            if (target[0] >= 0) {
                FUN_00517720_Flag(this, 0);
                return;
            }
            FUN_005177D0_SubStep(this);
            FUN_00516080_Route(this);
            if (target[0] >= 0) {
                FUN_00517720_Flag(this, 0);
                return;
            }
            byte35 = byte36;
            continue;
        default: {
            const uint8_t old = state;
            byte35 = 0;
            byte36 = 0;
            if (old != 1) {
                state = 1;
                stateStamp = AI_GAME_TICK;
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
