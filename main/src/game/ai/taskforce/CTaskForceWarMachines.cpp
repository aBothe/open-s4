/* game/ai/taskforce/CTaskForceWarMachines.cpp - CTaskForceWarMachines (see CTaskForceWarMachines.hpp). */
#include "s4.h"
#include "game/ai/taskforce/CTaskForceWarMachines.hpp"
#include "game/ai/AIObjectTable.hpp"
#include "game/ai/taskforce/CAITaskForce.hpp"

namespace game::ai::taskforce {

/* the game's printf-style log (0x508FA0, cdecl, format and arguments) */
#define FUN_00508FA0_Log ((int (CC_CDECL *)(const char *fmt, ...))0x00508FA0)

/* 0x5176D0 (thiscall, one stack argument, ret 4): the kind must be AI_TF_WAR_MACHINE_KIND and the member count must be
   below the limit. The log texts are the game's own strings at 0x660374 and 0x6603BC. */
bool CTaskForceWarMachines::IsAddEntityOk(uint32_t entity) {
    if (S4R_AIObjectTable_KindNibble(entity) == AI_TF_WAR_MACHINE_KIND) {
        if (memberCount < AI_TF_WAR_MACHINE_LIMIT) {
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
    S4R_CAITaskForceEx_ScalarDtor(reinterpret_cast<CAITaskForce *>(this), flags);
    return this;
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
