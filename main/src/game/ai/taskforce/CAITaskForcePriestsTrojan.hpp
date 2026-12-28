/* game/ai/taskforce/CAITaskForcePriestsTrojan.hpp - CAITaskForcePriestsTrojan (vtable 0x5F7880): the Trojan priest task force. It derives from
   CAITaskForcePriests and its vtable is the Priests table except slot 2 (0x516CF0, scalar deleting destructor). Namespace game::ai::taskforce. */
#ifndef S4R_CAITASKFORCEPRIESTSTROJAN_HPP
#define S4R_CAITASKFORCEPRIESTSTROJAN_HPP

#include "msvc6.h"
#include "game/ai/taskforce/CAITaskForcePriests.hpp"

namespace game::ai::taskforce {

#define VTBL_CAITaskForcePriestsTrojan ((const void *)EXE_ADDRESS(0x5F7880))

class CAITaskForcePriestsTrojan : public CAITaskForcePriests {
public:
    /* 0x516CF0 (vtable slot 2, thiscall, one stack argument (the flags), ret 4): the scalar deleting destructor. */
    CAITaskForcePriestsTrojan *ScalarDtor(uint32_t flags);
};

static_assert(sizeof(CAITaskForcePriestsTrojan) == sizeof(CAITaskForcePriests), "CAITaskForcePriestsTrojan adds no fields");

} /* namespace game::ai::taskforce */

/* hook entry point (CAITaskForcePriestsTrojan.cpp) */
game::ai::taskforce::CAITaskForce *CC_THISCALL S4R_CAITaskForcePriestsTrojan_ScalarDtor_516CF0(game::ai::taskforce::CAITaskForce *self, uint32_t flags); /* 0x516CF0 (slot 2, ret 4, vtable 0x5F7880) */

#endif
