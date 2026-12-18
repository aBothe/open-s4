/**
 * @file CAITaskForceDarkGardeners.cpp
 * @brief CAITaskForceDarkGardeners (namespace game::ai::taskforce): the dark gardeners task force
 * @details
 *   ScalarDtor (0x515330, vtable 0x5F76A0 slot 15, thiscall, ret 4): sets the base vtable 0x5F6988, runs CAITaskForce::DtorBody
 *   and frees the object when bit 0 of the flags is set (game_delete). The slot 2 entry of vtable 0x5F76A0 (0x515360) forwards
 *   to this member. The same body as CAITaskForceEx::ScalarDtor (0x50CB70).
 *   Not reached at runtime in romans1.
 */
#include "s4.h"
#include "game/ai/taskforce/CAITaskForceEx.hpp"
#include "game/ai/taskforce/CAITaskForceDarkGardeners.hpp"

namespace game::ai::taskforce {

/* 0x515330 (thiscall, flags, ret 4): the base vtable first (0x515350 stores 0x5F6988 and jumps to the base body 0x514720), then
   with bit 0 of flags the object is freed (game_delete, 0x5AFEF6). Same body as CAITaskForceEx::ScalarDtor (0x50CB70). */
CAITaskForce *CAITaskForceDarkGardeners::ScalarDtor(uint32_t flags) {
    *reinterpret_cast<uint32_t *>(this) = VTBL_CAITaskForceEx_Base;
    DtorBody();
    if (flags & 1) {
        game_delete(this);
    }
    return this;
}

} /* namespace game::ai::taskforce */

game::ai::taskforce::CAITaskForce *CC_THISCALL S4R_CAITaskForceDarkGardeners_ScalarDtor(game::ai::taskforce::CAITaskForce *self, uint32_t flags) {
    game::ai::taskforce::CAITaskForce *r =
        static_cast<game::ai::taskforce::CAITaskForceDarkGardeners *>(self)->ScalarDtor(flags);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
    return r;
}


game::ai::taskforce::CAITaskForce *CC_THISCALL S4R_CAITaskForceDarkGardeners_ScalarDtor_515360(game::ai::taskforce::CAITaskForce *self, uint32_t flags) {
    game::ai::taskforce::CAITaskForceDarkGardeners *obj = static_cast<game::ai::taskforce::CAITaskForceDarkGardeners *>(self);
    game::ai::taskforce::CAITaskForce *r = obj->ScalarDtor(flags);
    /* not a tail call: keeps the ret 4 of this slot visible to tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
    return r;
}
