/* game/ai/taskforce/CAITaskForceShamans.hpp - CAITaskForceShamans (vtable 0x5F766C): the shaman task force, derived from
   CAITaskForce. Its vtable slot 8 is the base's AssignKindTable (0x517C10), slot 10 (0x517AB0, StepState) is its own, and slot
   11 is the shared SetCurrent (0x516130). It does not derive from CAITaskForceDerived: its slot 10 is not 0x516DD0.
   The step (slot 10) switches on byte35 over the values 0x6B..0x70; 0x6D, 0x6E and every other value go to RunSubState
   (0x516260), which is not rebuilt yet and is called by address.
   Namespace game::ai::taskforce. */
#ifndef S4R_CAITASKFORCESHAMANS_HPP
#define S4R_CAITASKFORCESHAMANS_HPP

#include "msvc6.h"
#include "game/ai/taskforce/CAITaskForce.hpp"

namespace game::ai::taskforce {

#define VTBL_CAITaskForceShamans ((const void *)0x005F766C)

class CAITaskForceShamans : public CAITaskForce {
public:
    /* 0x517AB0 (vtable slot 10, thiscall, no arguments, ret 0): byte34 = 8, then byte35 selects a step (see the .cpp). */
    void StepState();
};

} /* namespace game::ai::taskforce */

/* hook entry points (CAITaskForceShamans.cpp) */
void CC_THISCALL S4R_CAITaskForceShamans_StepState_517AB0(game::ai::taskforce::CAITaskForceShamans *self); /* 0x517AB0 (thiscall, ret 0) */

#endif
