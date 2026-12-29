/* game/ai/taskforce/CAITaskForcePriestsMaya.hpp - CAITaskForcePriestsMaya (vtable 0x5F78BC): the maya priest task force (race 2 of CreateByRace). It derives from
   CAITaskForcePriests; its vtable differs from the other priests in slot 2 (the scalar deleting destructor, 0x516CC0), slot 12 (Pick,
   the candidate roll) and slot 13 (Search, RandomSpot at 0x517490). Namespace game::ai::taskforce. */
#ifndef S4R_CAITASKFORCEPRIESTSMAYA_HPP
#define S4R_CAITASKFORCEPRIESTSMAYA_HPP

#include "msvc6.h"
#include "game/ai/taskforce/CAINearbyCounts.hpp"
#include "game/ai/taskforce/CAITaskForcePriests.hpp"

namespace game::ai::taskforce {

class CAITaskForcePriestsMaya : public CAITaskForcePriests {
public:
    CAITaskForcePriestsMaya() {}

    /* slot 12 (the candidate roll of the maya priests; the body is the family Pick, see the .cpp) */
    int32_t Pick(const CAINearbyCounts &counts, uint32_t flags) override;
    /* slot 13 (the search of the maya priests: RandomSpot) */
    int32_t Search(int32_t type, int32_t startX, int32_t startY, int32_t unusedArg) override;
};

static_assert(sizeof(CAITaskForcePriestsMaya) == sizeof(CAITaskForcePriests), "CAITaskForcePriestsMaya adds no fields");

} /* namespace game::ai::taskforce */

/* hook entry point (CAITaskForcePriestsMaya.cpp): the scalar deleting destructor of vtable 0x5F78BC (slot 2) */
game::ai::taskforce::CAITaskForce *CC_THISCALL S4R_CAITaskForcePriestsMaya_ScalarDtor_516CC0(game::ai::taskforce::CAITaskForce *self, uint32_t flags); /* 0x516CC0 (slot 2, ret 4) */

#endif
