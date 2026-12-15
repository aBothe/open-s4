/* game/ai/taskforce/CAITaskForceDerived.hpp - CAITaskForceDerived: the base of the derived task forces, the families whose
   vtables share slot 10 (0x516DD0, TimedRetarget) and slot 11 (0x516130, SetCurrent): 0x5F7844 (priests), 0x5F78BC, 0x5F7934,
   0x5F7880, 0x5F78F8 and the others. It derives from CAITaskForce (base 0x4C bytes). Its own fields start at +0x50: the
   position (packed x << 16 | y, set by SetCurrent), three targets (their names are guesses) and the time before which the
   timed retarget only runs its sub-state (the AI clock). Slots 12 and 13 are virtual: each family's class overrides them, and
   the base's are _purecall (0x5B037A). Namespace game::ai::taskforce. */
#ifndef S4R_CAITASKFORCEDERIVED_HPP
#define S4R_CAITASKFORCEDERIVED_HPP

#include "msvc6.h"
#include "game/ai/taskforce/CAITaskForce.hpp"

namespace game::ai::taskforce {

class CAITaskForceDerived : public CAITaskForce {
public:
    uint8_t unknown4C[4];            /* +0x4C: not known */
    int32_t position50;              /* +0x50: the current position, packed (x << 16 | y); SetCurrent (0x516130) stores it */
    int32_t target[3];               /* +0x54..+0x5C: the queued targets, packed; -1 when empty (the same layout as the squad's) */
    uint32_t nextTime60;             /* +0x60: the AI clock (0x7D8950) before which TimedRetarget only runs RunSubState */

    /* 0x516DD0 (vtable slot 10, thiscall, no arguments, ret 0): when the clock is before nextTime60, RunSubState. Otherwise
       it finds a candidate among the child list (the object kinds allowed by the owner's player record, see the .cpp), asks
       the virtual slots 12 and 13 about it, and on success calls 0x5081A0 with (the object id, the two answers), stores
       nextTime60 = clock + 0x2D + a random 0..31 and runs RunSubState. With no candidate it stores clock + 0x1E and runs it too. */
    void TimedRetarget();
};

static_assert(offsetof(CAITaskForceDerived, position50) == 0x50, "CAITaskForceDerived::position50");
static_assert(offsetof(CAITaskForceDerived, target) == 0x54, "CAITaskForceDerived::target");
static_assert(offsetof(CAITaskForceDerived, nextTime60) == 0x60, "CAITaskForceDerived::nextTime60");

} /* namespace game::ai::taskforce */

/* hook entry point (CAITaskForceDerived.cpp) */
void CC_THISCALL S4R_CAITaskForceDerived_TimedRetarget_516DD0(game::ai::taskforce::CAITaskForceDerived *self); /* 0x516DD0 (ret 0) */

#endif
