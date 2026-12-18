/**
 * @file CAITaskForcePriestsMaya.cpp
 * @brief CAITaskForcePriestsMaya (namespace game::ai::taskforce): the maya priest task force
 * @details
 *   ScalarDtor (0x516CC0, vtable 0x5F78BC slot 2) runs the shared body (CAITaskForceEx::ScalarDtor, 0x50CB70).
 *   A subclass of CAITaskForcePriests; its vtable differs only in slot 2.
 */
#include "s4.h"
#include "game/ai/taskforce/CAITaskForcePriestsMaya.hpp"
#include "game/ai/taskforce/CAITaskForceEx.hpp"

namespace game::ai::taskforce {

/* 0x516CC0 (thiscall, ret 4), vtable slot 2: the shared task-force destructor body (CAITaskForceEx), frees the object when flags & 1. */
CAITaskForcePriestsMaya *CAITaskForcePriestsMaya::ScalarDtor(uint32_t flags) {
    return static_cast<CAITaskForcePriestsMaya *>(S4R_CAITaskForceEx_ScalarDtor(this, flags));
}

} /* namespace game::ai::taskforce */

game::ai::taskforce::CAITaskForce *CC_THISCALL S4R_CAITaskForcePriestsMaya_ScalarDtor_516CC0(game::ai::taskforce::CAITaskForce *self, uint32_t flags) {
    game::ai::taskforce::CAITaskForcePriestsMaya *r = reinterpret_cast<game::ai::taskforce::CAITaskForcePriestsMaya *>(self)->ScalarDtor(flags);
    /* not a tail call: keeps the ret 4 of this slot visible to tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
    return r;
}
