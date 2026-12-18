/**
 * @file CAITaskForceEx.cpp
 * @brief CAITaskForceEx (namespace game::ai::taskforce): the scalar destructor body shared by the task forces
 * @details
 *   ScalarDtor (0x50CB70, vtable 0x5F6988 slot 2, thiscall, ret 4): stores the CAITaskForceEx vtable, runs
 *   CAITaskForce::DtorBody and frees the object when bit 0 of the flags is set. This is the shared body of the derived
 *   destructors (the Priests variants, the Shamans, the Manakopters, the Dark Gardeners and the war machines).
 *   Not hit in the test maps.
 */
#include "s4.h"
#include "game/ai/taskforce/CAITaskForceEx.hpp"

namespace game::ai::taskforce {

/* 0x50CB70 (thiscall, ret 4), vtable slot 2: writes this vtable, runs the base body, frees the object when flags & 1. */
CAITaskForceEx *CAITaskForceEx::ScalarDtor(uint32_t flags) {
    vtable = VTBL_CAITaskForceEx;
    DtorBody();
    if (flags & 1)
        game_delete(static_cast<CAITaskForce *>(this));
    return this;
}

/* 0x515C40 (thiscall, ret 0): pops the first queued target. See the header. */
void CAITaskForceEx::PopTarget() {
    target[0] = target[1];
    target[1] = target[2];
    target[2] = game::map::MapPosition::None();
}

} /* namespace game::ai::taskforce */

game::ai::taskforce::CAITaskForce *CC_THISCALL S4R_CAITaskForceEx_ScalarDtor(game::ai::taskforce::CAITaskForce *self, uint32_t flags) {
    game::ai::taskforce::CAITaskForceEx *r = reinterpret_cast<game::ai::taskforce::CAITaskForceEx *>(self)->ScalarDtor(flags);
    /* not a tail call: keeps the ret 4 of this slot visible to tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
    return r;
}

/* 0x515C40 (thiscall, ret 0) */
void CC_THISCALL S4R_CAITaskForceEx_PopTarget(game::ai::taskforce::CAITaskForce *self) {
    static_cast<game::ai::taskforce::CAITaskForceEx *>(self)->PopTarget();
    S4R_NO_TAIL_JUMP();
}
