/* game/ai/taskforce/CAITaskForcePriestsViking.hpp - CAITaskForcePriestsViking (vtable 0x5F78F8): the viking priest task force (race 1 of CreateByRace). It derives from
   CAITaskForcePriests; its vtable differs from the other priests in slot 2 (the scalar deleting destructor, 0x516C90), slot 12 (Pick,
   the candidate roll) and slot 13 (Search, TypeSearch at 0x5172B0). Namespace game::ai::taskforce. */
#ifndef S4R_CAITASKFORCEPRIESTSVIKING_HPP
#define S4R_CAITASKFORCEPRIESTSVIKING_HPP

#include "msvc6.h"
#include "game/ai/taskforce/CAINearbyCounts.hpp"
#include "game/ai/taskforce/CAITaskForcePriests.hpp"

namespace game::ai::taskforce {

class CAITaskForcePriestsViking : public CAITaskForcePriests {
public:
    CAITaskForcePriestsViking() {}

    /* slot 12 (the candidate roll of the viking priests; the body is the family Pick, see the .cpp) */
    int32_t Pick(const CAINearbyCounts &counts, uint32_t flags) override;
    /* slot 13 (the search of the viking priests: TypeSearch) */
    int32_t Search(int32_t type, int32_t startX, int32_t startY, int32_t unusedArg) override;
};

static_assert(sizeof(CAITaskForcePriestsViking) == sizeof(CAITaskForcePriests), "CAITaskForcePriestsViking adds no fields");

} /* namespace game::ai::taskforce */

/* hook entry point (CAITaskForcePriestsViking.cpp): the scalar deleting destructor of vtable 0x5F78F8 (slot 2) */
game::ai::taskforce::CAITaskForce *CC_THISCALL S4R_CAITaskForcePriestsViking_ScalarDtor_516C90(game::ai::taskforce::CAITaskForce *self, uint32_t flags); /* 0x516C90 (slot 2, ret 4) */

#endif
