/**
 * @file CAITaskForcePriestsRoman.cpp
 * @brief CAITaskForcePriestsRoman (namespace game::ai::taskforce): the roman priest task force
 * @details
 *   Pick (slot 12) is S4R_CAITaskForceDerived_Pick_516F40 and Search (slot 13) is the family's KindSearch (0x517120). The scalar deleting destructor
 *   (0x516C60, slot 2) is the base's (CAITaskForce::ScalarDtor).
 */
#include "s4.h"
#include "game/ai/taskforce/CAITaskForcePriestsRoman.hpp"
#include "game/ai/taskforce/CAITaskForceDerived.hpp"

namespace game::ai::taskforce {

/* the candidate roll of the family: the stdcall body at S4R_CAITaskForceDerived_Pick_516F40 (the flags and the counts are passed on) */
int32_t CAITaskForcePriestsRoman::Pick(const CAINearbyCounts &counts, uint32_t flags)
{
    return S4R_CAITaskForceDerived_Pick_516F40(counts, flags);
}

/* the search of the family: KindSearch at 0x517120 */
int32_t CAITaskForcePriestsRoman::Search(int32_t type, int32_t startX, int32_t startY, int32_t unusedArg)
{
    return KindSearch(type, startX, startY, unusedArg);
}

} /* namespace game::ai::taskforce */

game::ai::taskforce::CAITaskForce *CC_THISCALL S4R_CAITaskForcePriestsRoman_ScalarDtor_516C60(game::ai::taskforce::CAITaskForce *self, uint32_t flags) {
    game::ai::taskforce::CAITaskForce *r = self->ScalarDtor(flags);
    /* not a tail call: keeps the ret 4 of this slot visible to tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
    return r;
}
