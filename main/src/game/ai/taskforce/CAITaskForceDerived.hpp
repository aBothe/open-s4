/* game/ai/taskforce/CAITaskForceDerived.hpp - CAITaskForceDerived: the base of the derived task forces, the families whose
   vtables share slot 10 (0x516DD0, TimedRetarget) and slot 11 (0x516130, SetCurrent): 0x5F7844 (priests), 0x5F78BC, 0x5F7934,
   0x5F7880, 0x5F78F8 and the others. It derives from CAITaskForceEx (0x60 bytes). Its own field is the time before which the
   timed retarget only runs its sub-state (the AI clock). Slots 12 and 13 are virtual: each family's class overrides them, and
   the base's are _purecall (0x5B037A). Namespace game::ai::taskforce. */
#ifndef S4R_CAITASKFORCEDERIVED_HPP
#define S4R_CAITASKFORCEDERIVED_HPP

#include "msvc6.h"
#include "game/ai/taskforce/CAITaskForceEx.hpp"

namespace game::ai::taskforce {

class CAITaskForceDerived : public CAITaskForceEx {
public:
    uint32_t nextTime60;             /* +0x60: the AI clock (0x7D8950) before which TimedRetarget only runs RunSubState */

    /* 0x516DD0 (vtable slot 10, thiscall, no arguments, ret 0): when the clock is before nextTime60, RunSubState. Otherwise
       it finds a candidate among the child list (the object kinds allowed by the owner's player record, see the .cpp), asks
       the virtual slots 12 and 13 about it, and on success calls 0x5081A0 with (the object id, the two answers), stores
       nextTime60 = clock + 0x2D + a random 0..31 and runs RunSubState. With no candidate it stores clock + 0x1E and runs it too. */
    void TimedRetarget();
    /* vtable slot 12 (thiscall, two stack arguments: the counts, the mask; ret 8; returns the first answer as int32). The name
       is the same in the Maya, Roman, Trojan and Viking vtables; the priests' vtable has _purecall there. Virtual dispatch. */
    int32_t Pick(const CAINearbyCounts *counts, int32_t mask) {
        return reinterpret_cast<int32_t (CC_THISCALL *)(void *, const CAINearbyCounts *, int32_t)>(VFUNC(this, 12))(this, counts, mask);
    }
    /* 0x5081A0 (cdecl, three stack arguments: the object id, a, b; ret 0): SendResult. The object of the id (CObjectList) must be a
       settler (ObjectKind::Settler) with the flag Bit25 and the type 0x2D; then a record of nine dwords is built from the two answers
       (the first dword is 0x5C2524, the second 3, the third a, the fourth the owner player, the sixth b, the last 0; the record's
       dwords 6 and 7 are not set by the original and are zeroed here) and the object's vtable slot 0x50 is called with it
       (thiscall on the object, one stack argument). Other objects return at once. */
    static void SendResult(uint32_t id, int32_t a, int32_t b);
};

static_assert(offsetof(CAITaskForceDerived, nextTime60) == 0x60, "CAITaskForceDerived::nextTime60");

} /* namespace game::ai::taskforce */

/* hook entry point (CAITaskForceDerived.cpp) */
void CC_THISCALL S4R_CAITaskForceDerived_TimedRetarget_516DD0(game::ai::taskforce::CAITaskForceDerived *self); /* 0x516DD0 (ret 0) */
void CC_CDECL S4R_CAITaskForceDerived_SendResult(uint32_t id, int32_t a, int32_t b); /* 0x5081A0 (cdecl, ret 0) */

#endif
