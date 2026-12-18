/**
 * @file CAITaskForcePriestsTrojan.cpp
 * @brief CAITaskForcePriestsTrojan (namespace game::ai::taskforce): the trojan priest task force
 * @details
 *   ScalarDtor (0x516CF0, vtable 0x5F7880 slot 2) runs the shared body (CAITaskForceEx::ScalarDtor, 0x50CB70).
 *   A subclass of CAITaskForcePriests; its vtable differs only in slot 2.
 */
#include "s4.h"
#include "game/ai/taskforce/CAITaskForcePriestsTrojan.hpp"
#include "game/ai/taskforce/CAITaskForceEx.hpp"

namespace game::ai::taskforce {

/* 0x516CF0 (thiscall, ret 4), vtable slot 2: the shared task-force destructor body (CAITaskForceEx), frees the object when flags & 1. */
CAITaskForcePriestsTrojan *CAITaskForcePriestsTrojan::ScalarDtor(uint32_t flags) {
    return static_cast<CAITaskForcePriestsTrojan *>(S4R_CAITaskForceEx_ScalarDtor(this, flags));
}

} /* namespace game::ai::taskforce */

game::ai::taskforce::CAITaskForce *CC_THISCALL S4R_CAITaskForcePriestsTrojan_ScalarDtor_516CF0(game::ai::taskforce::CAITaskForce *self, uint32_t flags) {
    game::ai::taskforce::CAITaskForcePriestsTrojan *r = reinterpret_cast<game::ai::taskforce::CAITaskForcePriestsTrojan *>(self)->ScalarDtor(flags);
    /* not a tail call: keeps the ret 4 of this slot visible to tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
    return r;
}
