/**
 * @file CAITaskForcePriests.cpp
 * @brief CAITaskForcePriests (namespace game::ai::taskforce): the priest task force base
 * @details
 *   IsAddEntityOk (0x516DA0, vtable 0x5F7844 slot 9, static, stdcall, ret 4): true when the entity's kind nibble
 *   (AIObjectTable::ObjectKindNibble) is 6; else it logs the game's string at 0x660330 through 0x508FA0 and returns false.
 *   ScalarDtor (0x516AB0, vtable 0x5F7844 slot 2) runs the shared body (CAITaskForceEx::ScalarDtor, 0x50CB70).
 *   The class derives from CAITaskForceDerived. The Roman, Viking, Maya and Trojan variants are in their own files.
 */
#include "s4.h"
#include "game/ai/taskforce/CAITaskForcePriests.hpp"
#include "game/ai/taskforce/CAITaskForceEx.hpp"
#include "game/ai/AIObjectTable.hpp"
#include "game/ai/AILog.hpp"

namespace game::ai::taskforce {

/* the game's printf-style log (0x508FA0, cdecl, format and arguments) */

/* 0x516DA0 (stdcall, one argument, ret 4; no this): the kind of the entity must be AI_TF_PRIEST_KIND. The log text is the
   game's own string at 0x660330. */
bool CAITaskForcePriests::IsAddEntityOk(uint32_t entity) {
    if (S4R_AIObjectTable_KindNibble(entity) == AI_TF_PRIEST_KIND) {
        return true;
    }
    S4R_AILog("CAITaskForcePriests::IsAddEntityOk(): Entity %i is not a priest!", entity);
    return false;
}

/* 0x516AB0 (thiscall, ret 4), vtable slot 2: the shared task-force destructor body (CAITaskForceEx). */
CAITaskForcePriests *CAITaskForcePriests::ScalarDtor(uint32_t flags) {
    return static_cast<CAITaskForcePriests *>(S4R_CAITaskForceEx_ScalarDtor(this, flags));
}

/* 0x516A80 (thiscall, three stack arguments, ret 0xC; returns this): the priest constructor. The base constructor (0x514690)
   gets flagsA, the list index 3, the subtype and flagsB; then the vtable 0x5F7844 is stored and nextTime60 is cleared. */
CAITaskForcePriests *CAITaskForcePriests::Construct(uint32_t flagsA, int32_t subtypeIn, uint32_t flagsB)
{
    CAITaskForce::Construct(flagsA, 3, subtypeIn, flagsB);
    vtable = VTBL_CAITaskForcePriests;
    nextTime60 = 0;
    return this;
}

} /* namespace game::ai::taskforce */

/* 0x516A80 */
game::ai::taskforce::CAITaskForcePriests *CC_THISCALL S4R_CAITaskForcePriests_Construct(game::ai::taskforce::CAITaskForcePriests *self, uint32_t flagsA, int32_t subtypeIn, uint32_t flagsB) {
    game::ai::taskforce::CAITaskForcePriests *r = self->Construct(flagsA, subtypeIn, flagsB);
    /* not a tail call: a jump at the end would hide this function's ret 0xC from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}

game::ai::taskforce::CAITaskForce *CC_THISCALL S4R_CAITaskForcePriests_ScalarDtor_516AB0(game::ai::taskforce::CAITaskForce *self, uint32_t flags) {
    game::ai::taskforce::CAITaskForcePriests *r = reinterpret_cast<game::ai::taskforce::CAITaskForcePriests *>(self)->ScalarDtor(flags);
    /* not a tail call: keeps the ret 4 of this slot visible to tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
    return r;
}

bool CC_STDCALL S4R_CAITaskForcePriests_IsAddEntityOk_516DA0(uint32_t entity) {
    bool r = game::ai::taskforce::CAITaskForcePriests::IsAddEntityOk(entity);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
    return r;
}
