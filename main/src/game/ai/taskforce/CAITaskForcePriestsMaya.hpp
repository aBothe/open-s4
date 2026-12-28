/* game/ai/taskforce/CAITaskForcePriestsMaya.hpp - CAITaskForcePriestsMaya (vtable 0x5F78BC): the Maya priest task force. It derives from
   CAITaskForcePriests and its vtable is the Priests table except slot 2 (0x516CC0, scalar deleting destructor). Namespace game::ai::taskforce. */
#ifndef S4R_CAITASKFORCEPRIESTSMAYA_HPP
#define S4R_CAITASKFORCEPRIESTSMAYA_HPP

#include "msvc6.h"
#include "game/ai/taskforce/CAITaskForcePriests.hpp"

namespace game::ai::taskforce {

#define VTBL_CAITaskForcePriestsMaya ((const void *)EXE_ADDRESS(0x5F78BC))

class CAITaskForcePriestsMaya : public CAITaskForcePriests {
public:
    /* 0x516CC0 (vtable slot 2, thiscall, one stack argument (the flags), ret 4): the scalar deleting destructor. */
    CAITaskForcePriestsMaya *ScalarDtor(uint32_t flags);
};

static_assert(sizeof(CAITaskForcePriestsMaya) == sizeof(CAITaskForcePriests), "CAITaskForcePriestsMaya adds no fields");

} /* namespace game::ai::taskforce */

/* hook entry point (CAITaskForcePriestsMaya.cpp) */
game::ai::taskforce::CAITaskForce *CC_THISCALL S4R_CAITaskForcePriestsMaya_ScalarDtor_516CC0(game::ai::taskforce::CAITaskForce *self, uint32_t flags); /* 0x516CC0 (slot 2, ret 4, vtable 0x5F78BC) */

#endif
