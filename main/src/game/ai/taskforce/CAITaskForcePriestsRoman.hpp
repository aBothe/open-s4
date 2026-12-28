/* game/ai/taskforce/CAITaskForcePriestsRoman.hpp - CAITaskForcePriestsRoman (vtable 0x5F7934): the Roman priest task force. It derives from
   CAITaskForcePriests and its vtable is the Priests table except slot 2 (0x516C60, scalar deleting destructor). Namespace game::ai::taskforce. */
#ifndef S4R_CAITASKFORCEPRIESTSROMAN_HPP
#define S4R_CAITASKFORCEPRIESTSROMAN_HPP

#include "msvc6.h"
#include "game/ai/taskforce/CAITaskForcePriests.hpp"

namespace game::ai::taskforce {

#define VTBL_CAITaskForcePriestsRoman ((const void *)EXE_ADDRESS(0x5F7934))

class CAITaskForcePriestsRoman : public CAITaskForcePriests {
public:
    /* 0x516C60 (vtable slot 2, thiscall, one stack argument (the flags), ret 4): the scalar deleting destructor. */
    CAITaskForcePriestsRoman *ScalarDtor(uint32_t flags);
};

static_assert(sizeof(CAITaskForcePriestsRoman) == sizeof(CAITaskForcePriests), "CAITaskForcePriestsRoman adds no fields");

} /* namespace game::ai::taskforce */

/* hook entry point (CAITaskForcePriestsRoman.cpp) */
game::ai::taskforce::CAITaskForce *CC_THISCALL S4R_CAITaskForcePriestsRoman_ScalarDtor_516C60(game::ai::taskforce::CAITaskForce *self, uint32_t flags); /* 0x516C60 (slot 2, ret 4, vtable 0x5F7934) */

#endif
