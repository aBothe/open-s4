/* game/ai/taskforce/CAITaskForcePriestsTrojan.hpp - CAITaskForcePriestsTrojan (vtable 0x5F7880): the trojan priest task force (race 4 of CreateByRace). It derives from
   CAITaskForcePriests; its vtable differs from the other priests in slot 2 (the scalar deleting destructor, 0x516CF0), slot 12 (Pick,
   the candidate roll) and slot 13 (Search, NearestObject at 0x517650). Namespace game::ai::taskforce. */
#ifndef S4R_CAITASKFORCEPRIESTSTROJAN_HPP
#define S4R_CAITASKFORCEPRIESTSTROJAN_HPP

#include "msvc6.h"
#include "game/ai/taskforce/CAINearbyCounts.hpp"
#include "game/ai/taskforce/CAITaskForcePriests.hpp"

namespace game::ai::taskforce {

class CAITaskForcePriestsTrojan : public CAITaskForcePriests {
public:
    CAITaskForcePriestsTrojan() {}

    /* slot 12 (the candidate roll of the trojan priests; the body is the family Pick, see the .cpp) */
    int32_t Pick(const CAINearbyCounts &counts, uint32_t flags) override;
    /* slot 13 (the search of the trojan priests: NearestObject) */
    int32_t Search(int32_t type, int32_t startX, int32_t startY, int32_t unusedArg) override;
};

static_assert(sizeof(CAITaskForcePriestsTrojan) == sizeof(CAITaskForcePriests), "CAITaskForcePriestsTrojan adds no fields");

} /* namespace game::ai::taskforce */

/* hook entry point (CAITaskForcePriestsTrojan.cpp): the scalar deleting destructor of vtable 0x5F7880 (slot 2) */
game::ai::taskforce::CAITaskForce *CC_THISCALL S4R_CAITaskForcePriestsTrojan_ScalarDtor_516CF0(game::ai::taskforce::CAITaskForce *self, uint32_t flags); /* 0x516CF0 (slot 2, ret 4) */

#endif
