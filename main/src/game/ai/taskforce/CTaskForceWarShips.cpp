/**
 * @file CTaskForceWarShips.cpp
 * @brief CTaskForceWarShips (namespace game::ai::taskforce): the war ships task force
 * @details
 *   IsAddEntityOk (0x5179A0, vtable 0x5F76D4 slot 9, static, no this): true when the entity's kind nibble is 0x0A;
 *   else it logs the game's string at 0x6603FC through 0x508FA0 and returns false. The class derives from CAITaskForceEx.
 *   Not reached at runtime in the test maps.
 */
#include "s4.h"
#include "game/ai/taskforce/CTaskForceWarShips.hpp"
#include "game/ai/AIObjectTable.hpp"
#include "game/ai/AILog.hpp"

namespace game::ai::taskforce {

/* the game's printf-style log (0x508FA0, cdecl, format and arguments) */

/* 0x5179A0 (stdcall, one argument, ret 4; no this): the kind of the entity must be AI_TF_WAR_SHIP_KIND. The log text is the
   game's own string at 0x6603FC. */
bool CTaskForceWarShips::IsAddEntityOk(uint32_t entity) {
    return EntityIsWarShip(entity);
}

bool CTaskForceWarShips::EntityIsWarShip(uint32_t entity) {
    if (S4R_AIObjectTable_KindNibble(entity) == AI_TF_WAR_SHIP_KIND) {
        return true;
    }
    S4R_AILog("CTaskForceWarShips::IsAddEntityOk(): Entity %i is not a war ship!", entity);
    return false;
}

} /* namespace game::ai::taskforce */

bool CC_STDCALL S4R_CTaskForceWarShips_IsAddEntityOk_5179A0(uint32_t entity) {
    bool r = game::ai::taskforce::CTaskForceWarShips::EntityIsWarShip(entity);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
    return r;
}
