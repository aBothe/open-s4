/* game/ai/taskforce/CTaskForceWarShips.cpp - CTaskForceWarShips (see CTaskForceWarShips.hpp). */
#include "s4.h"
#include "game/ai/taskforce/CTaskForceWarShips.hpp"
#include "game/ai/AIObjectTable.hpp"

namespace game::ai::taskforce {

/* the game's printf-style log (0x508FA0, cdecl, format and arguments) */
#define FUN_00508FA0_Log ((int (CC_CDECL *)(const char *fmt, ...))0x00508FA0)

/* 0x5179A0 (stdcall, one argument, ret 4; no this): the kind of the entity must be AI_TF_WAR_SHIP_KIND. The log text is the
   game's own string at 0x6603FC. */
bool CTaskForceWarShips::IsAddEntityOk(uint32_t entity) {
    if (S4R_AIObjectTable_KindNibble(entity) == AI_TF_WAR_SHIP_KIND) {
        return true;
    }
    FUN_00508FA0_Log("CTaskForceWarShips::IsAddEntityOk(): Entity %i is not a war ship!", entity);
    return false;
}

} /* namespace game::ai::taskforce */

bool CC_STDCALL S4R_CTaskForceWarShips_IsAddEntityOk_5179A0(uint32_t entity) {
    bool r = game::ai::taskforce::CTaskForceWarShips::IsAddEntityOk(entity);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
    return r;
}
