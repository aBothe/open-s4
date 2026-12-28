/* game/ai/taskforce/CAITaskForcePriestsViking.hpp - CAITaskForcePriestsViking (vtable 0x5F78F8): the Viking priest task force. It derives from
   CAITaskForcePriests and its vtable is the Priests table except slot 2 (0x516C90, scalar deleting destructor). Namespace game::ai::taskforce. */
#ifndef S4R_CAITASKFORCEPRIESTSVIKING_HPP
#define S4R_CAITASKFORCEPRIESTSVIKING_HPP

#include "msvc6.h"
#include "game/ai/taskforce/CAITaskForcePriests.hpp"

namespace game::ai::taskforce {

#define VTBL_CAITaskForcePriestsViking ((const void *)EXE_ADDRESS(0x5F78F8))

class CAITaskForcePriestsViking : public CAITaskForcePriests {
public:
    /* 0x516C90 (vtable slot 2, thiscall, one stack argument (the flags), ret 4): the scalar deleting destructor. */
    CAITaskForcePriestsViking *ScalarDtor(uint32_t flags);
};

static_assert(sizeof(CAITaskForcePriestsViking) == sizeof(CAITaskForcePriests), "CAITaskForcePriestsViking adds no fields");

} /* namespace game::ai::taskforce */

/* hook entry point (CAITaskForcePriestsViking.cpp) */
game::ai::taskforce::CAITaskForce *CC_THISCALL S4R_CAITaskForcePriestsViking_ScalarDtor_516C90(game::ai::taskforce::CAITaskForce *self, uint32_t flags); /* 0x516C90 (slot 2, ret 4, vtable 0x5F78F8) */

#endif
