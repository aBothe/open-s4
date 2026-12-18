/* game/ai/taskforce/CAITaskForceEx.hpp - CAITaskForceEx (RTTI, vtable 0x5F6988): the base of every task force but the reservoir.
   Their destructors store this vtable before the base body, and their vtables share its slots 0 and 1 (0x515B70, 0x515BD0),
   which persist what it adds to CAITaskForce (0x50 bytes): the position at +0x50 and three targets at +0x54. Its scalar deleting destructor is slot 2
   (0x50CB70): it writes this vtable, runs the base body (CAITaskForce::DtorBody, 0x514720) and frees the object when bit 0
   of the flags is set. Namespace game::ai::taskforce. */
#ifndef S4R_CAITASKFORCEEX_HPP
#define S4R_CAITASKFORCEEX_HPP

#include "msvc6.h"
#include "game/map/MapPosition.hpp"
#include "game/ai/taskforce/CAITaskForce.hpp"

namespace game::ai::taskforce {

#define VTBL_CAITaskForceEx ((const void *)0x005F6988)

class CAITaskForceEx : public CAITaskForce {
public:
    game::map::MapPosition position50;              /* +0x50: the current position, packed (x in the low word, y in the high word); SetCurrent (0x516130) stores it */
    game::map::MapPosition target[3]; /* +0x54..+0x5C: the queued targets, packed; MapPosition::None() when empty (0x515C30 clears them, 0x515C40 pops) */

    /* 0x50CB70 (vtable slot 2, thiscall, one stack argument (the flags), ret 4): the scalar deleting destructor. */
    CAITaskForceEx *ScalarDtor(uint32_t flags);

    /* 0x515C40 (thiscall, no arguments, ret 0): pops the first queued target: target[0] = target[1], target[1] = target[2],
       target[2] = -1. */
    void PopTarget();
};

static_assert(offsetof(CAITaskForceEx, position50) == 0x50, "CAITaskForceEx::position50");
static_assert(offsetof(CAITaskForceEx, target) == 0x54, "CAITaskForceEx::target");
static_assert(sizeof(CAITaskForceEx) == 0x60, "CAITaskForceEx size");

} /* namespace game::ai::taskforce */

/* hook entry point (CAITaskForceEx.cpp). The task-force wrappers of CAITaskForce.cpp call it too. */
game::ai::taskforce::CAITaskForce *CC_THISCALL S4R_CAITaskForceEx_ScalarDtor(game::ai::taskforce::CAITaskForce *self, uint32_t flags); /* 0x50CB70 (slot 2, ret 4) */
void CC_THISCALL S4R_CAITaskForceEx_PopTarget(game::ai::taskforce::CAITaskForce *self); /* 0x515C40 (thiscall, ret 0) */

#endif
