/* game/ai/taskforce/CAITaskForcePriestsRoman.hpp - CAITaskForcePriestsRoman (vtable 0x5F7934): the roman priest task force (race 0 of CreateByRace). It derives from
   CAITaskForcePriests; its vtable differs from the other priests in slot 2 (the scalar deleting destructor, 0x516C60), slot 12 (Pick,
   the candidate roll) and slot 13 (Search, KindSearch at 0x517120). Namespace game::ai::taskforce. */
#ifndef S4R_CAITASKFORCEPRIESTSROMAN_HPP
#define S4R_CAITASKFORCEPRIESTSROMAN_HPP

#include "msvc6.h"
#include "game/ai/taskforce/CAINearbyCounts.hpp"
#include "game/ai/taskforce/CAITaskForcePriests.hpp"

namespace game::ai::taskforce {

class CAITaskForcePriestsRoman : public CAITaskForcePriests {
public:
    CAITaskForcePriestsRoman() {}

    /* slot 12 (the candidate roll of the roman priests; the body is the family Pick, see the .cpp) */
    int32_t Pick(const CAINearbyCounts &counts, uint32_t flags) override;
    /* slot 13 (the search of the roman priests: KindSearch) */
    int32_t Search(int32_t type, int32_t startX, int32_t startY, int32_t unusedArg) override;
};

static_assert(sizeof(CAITaskForcePriestsRoman) == sizeof(CAITaskForcePriests), "CAITaskForcePriestsRoman adds no fields");

} /* namespace game::ai::taskforce */

/* hook entry point (CAITaskForcePriestsRoman.cpp): the scalar deleting destructor of vtable 0x5F7934 (slot 2) */
game::ai::taskforce::CAITaskForce *CC_THISCALL S4R_CAITaskForcePriestsRoman_ScalarDtor_516C60(game::ai::taskforce::CAITaskForce *self, uint32_t flags); /* 0x516C60 (slot 2, ret 4) */

#endif
