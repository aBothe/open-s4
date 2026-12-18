/* game/ai/taskforce/CAITaskForceEx.cpp - CAITaskForceEx (see CAITaskForceEx.hpp). */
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
    target[2] = -1;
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
