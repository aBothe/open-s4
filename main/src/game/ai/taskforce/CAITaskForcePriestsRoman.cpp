/**
 * @file CAITaskForcePriestsRoman.cpp
 * @brief CAITaskForcePriestsRoman (namespace game::ai::taskforce): the roman priest task force
 * @details
 *   ScalarDtor (0x516C60, vtable 0x5F7934 slot 2) runs the shared body (CAITaskForceEx::ScalarDtor, 0x50CB70).
 *   A subclass of CAITaskForcePriests; its vtable differs only in slot 2.
 */
#include "s4.h"
#include "game/ai/taskforce/CAITaskForcePriestsRoman.hpp"
#include "game/ai/taskforce/CAITaskForceEx.hpp"

namespace game::ai::taskforce {

/* 0x516C60 (thiscall, ret 4), vtable slot 2: the shared task-force destructor body (CAITaskForceEx), frees the object when flags & 1. */
CAITaskForcePriestsRoman *CAITaskForcePriestsRoman::ScalarDtor(uint32_t flags) {
    return static_cast<CAITaskForcePriestsRoman *>(S4R_CAITaskForceEx_ScalarDtor(this, flags));
}

} /* namespace game::ai::taskforce */

game::ai::taskforce::CAITaskForce *CC_THISCALL S4R_CAITaskForcePriestsRoman_ScalarDtor_516C60(game::ai::taskforce::CAITaskForce *self, uint32_t flags) {
    game::ai::taskforce::CAITaskForcePriestsRoman *r = reinterpret_cast<game::ai::taskforce::CAITaskForcePriestsRoman *>(self)->ScalarDtor(flags);
    /* not a tail call: keeps the ret 4 of this slot visible to tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
    return r;
}
