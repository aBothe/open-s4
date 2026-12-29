/**
 * @file CAITaskForcePriestsViking.cpp
 * @brief CAITaskForcePriestsViking (namespace game::ai::taskforce): the viking priest task force
 * @details
 *   Pick (slot 12) is S4R_CAITaskForceDerived_Pick_5171B0 and Search (slot 13) is the family's TypeSearch (0x5172B0). The scalar deleting destructor
 *   (0x516C90, slot 2) is the base's (CAITaskForce::ScalarDtor).
 */
#include "s4.h"
#include "game/ai/taskforce/CAITaskForcePriestsViking.hpp"
#include "game/ai/taskforce/CAITaskForceDerived.hpp"

namespace game::ai::taskforce {

/* the candidate roll of the family: the stdcall body at S4R_CAITaskForceDerived_Pick_5171B0 (the flags and the counts are passed on) */
int32_t CAITaskForcePriestsViking::Pick(const CAINearbyCounts &counts, uint32_t flags)
{
    return S4R_CAITaskForceDerived_Pick_5171B0(counts, flags);
}

/* the search of the family: TypeSearch at 0x5172B0 */
int32_t CAITaskForcePriestsViking::Search(int32_t type, int32_t startX, int32_t startY, int32_t unusedArg)
{
    return TypeSearch(type, startX, startY, unusedArg);
}

} /* namespace game::ai::taskforce */

game::ai::taskforce::CAITaskForce *CC_THISCALL S4R_CAITaskForcePriestsViking_ScalarDtor_516C90(game::ai::taskforce::CAITaskForce *self, uint32_t flags) {
    game::ai::taskforce::CAITaskForce *r = self->ScalarDtor(flags);
    /* not a tail call: keeps the ret 4 of this slot visible to tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
    return r;
}
