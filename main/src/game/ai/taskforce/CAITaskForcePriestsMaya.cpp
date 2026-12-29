/**
 * @file CAITaskForcePriestsMaya.cpp
 * @brief CAITaskForcePriestsMaya (namespace game::ai::taskforce): the maya priest task force
 * @details
 *   Pick (slot 12) is S4R_CAITaskForceDerived_Pick_517380 and Search (slot 13) is the family's RandomSpot (0x517490). The scalar deleting destructor
 *   (0x516CC0, slot 2) is the base's (CAITaskForce::ScalarDtor).
 */
#include "s4.h"
#include "game/ai/taskforce/CAITaskForcePriestsMaya.hpp"
#include "game/ai/taskforce/CAITaskForceDerived.hpp"

namespace game::ai::taskforce {

/* the candidate roll of the family: the stdcall body at S4R_CAITaskForceDerived_Pick_517380 (the flags and the counts are passed on) */
int32_t CAITaskForcePriestsMaya::Pick(const CAINearbyCounts &counts, uint32_t flags)
{
    return S4R_CAITaskForceDerived_Pick_517380(counts, flags);
}

/* the search of the family: RandomSpot at 0x517490 */
int32_t CAITaskForcePriestsMaya::Search(int32_t type, int32_t startX, int32_t startY, int32_t unusedArg)
{
    return RandomSpot(type, startX, startY, unusedArg);
}

} /* namespace game::ai::taskforce */

game::ai::taskforce::CAITaskForce *CC_THISCALL S4R_CAITaskForcePriestsMaya_ScalarDtor_516CC0(game::ai::taskforce::CAITaskForce *self, uint32_t flags) {
    game::ai::taskforce::CAITaskForce *r = self->ScalarDtor(flags);
    /* not a tail call: keeps the ret 4 of this slot visible to tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
    return r;
}
