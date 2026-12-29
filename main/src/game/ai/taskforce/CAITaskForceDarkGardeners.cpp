/**
 * @file CAITaskForceDarkGardeners.cpp
 * @brief CAITaskForceDarkGardeners (namespace game::ai::taskforce): the dark gardeners task force
 * @details
 *   Slot 2 (0x515360) and the 0x515330 entry are the base's scalar deleting destructor (CAITaskForce::ScalarDtor).
 *   Slot 8 (Assign) is AssignKind (0x517A20) and slot 10 (StepState) is the tick (0x5179D0, CAITaskForceEx::Tick).
 */
#include "s4.h"
#include "game/ai/taskforce/CAITaskForceDarkGardeners.hpp"

namespace game::ai::taskforce {

/* 0x517A20 (slot 8, thiscall, ret 0xC; returns a bool): the kind assignment of the Ex base */
bool CAITaskForceDarkGardeners::Assign(uint32_t kind, uint32_t id, uint32_t bits)
{
    return AssignKind(kind, id, bits);
}

/* 0x5179D0 (slot 10, thiscall, ret 0): the tick */
void CAITaskForceDarkGardeners::StepState()
{
    Tick();
}

} /* namespace game::ai::taskforce */

/* 0x515330 (thiscall, ret 4) */
game::ai::taskforce::CAITaskForce *CC_THISCALL S4R_CAITaskForceDarkGardeners_ScalarDtor(game::ai::taskforce::CAITaskForce *self, uint32_t flags) {
    game::ai::taskforce::CAITaskForce *r = self->ScalarDtor(flags);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
    return r;
}

/* 0x515360 (slot 2, thiscall, ret 4) */
game::ai::taskforce::CAITaskForce *CC_THISCALL S4R_CAITaskForceDarkGardeners_ScalarDtor_515360(game::ai::taskforce::CAITaskForce *self, uint32_t flags) {
    game::ai::taskforce::CAITaskForce *r = self->ScalarDtor(flags);
    /* not a tail call: keeps the ret 4 of this slot visible to tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
    return r;
}
