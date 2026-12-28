/**
 * @file CGarrisonPlan.cpp
 * @brief CGarrisonPlan (guess: the 20-byte record of a garrison building's second list)
 * @details
 *   `src/game/garrison/CGarrisonPlan.cpp` (with `CGarrisonPlan.hpp`)
 *   `CGarrisonPlanList::CopyDown` (0x4635C0): the same copy for 20-byte records, the owner's list at +0xC0.
 *
 *   `src/game/garrison/CGarrisonPlan.cpp` (with `CGarrisonPlan.hpp`)
 *   the insert of the plan list `CGarrisonPlanList::InsertN` (0x4632F0): the same insert for 20-byte records; the original's copy (0x463630) moves all five dwords, so the rebuilt copy is exact.
 */

/* game/garrison/CGarrisonPlan.cpp - the hook of the garrison plan list's CopyDown, 0x4635C0 (the body is msvc6::Vector::CopyDown). */
#include "msvc6.h"
#include "game/garrison/CGarrisonPlan.hpp"

game::garrison::CGarrisonPlan *CC_THISCALL S4R_CGarrisonPlanList_CopyDown(game::garrison::CGarrisonPlanList *self,
                                                                          game::garrison::CGarrisonPlan *dest,
                                                                          const game::garrison::CGarrisonPlan *src)
{
    return self->CopyDown(dest, src);
}

void CC_THISCALL S4R_CGarrisonPlanList_InsertN(game::garrison::CGarrisonPlanList *self, game::garrison::CGarrisonPlan *pos,
                                               unsigned count, const game::garrison::CGarrisonPlan *value)
{
    self->InsertN(pos, count, value);
}

/* 0x463630 (cdecl, two arguments; ret 0): the element copy of the plan list; all five dwords */
void game::garrison::CGarrisonPlan::CopyElement(game::garrison::CGarrisonPlan *dest, const game::garrison::CGarrisonPlan *src)
{
    if (!dest)
        return;
    dest->targetCount = src->targetCount;
    dest->goodsKind = src->goodsKind;
    dest->requestedCount = src->requestedCount;
    dest->deliveredCount = src->deliveredCount;
    dest->lastDeliveryTick = src->lastDeliveryTick;
}

/* 0x463630: thunk to CGarrisonPlan::CopyElement (cdecl, ret 0) */
void CC_CDECL S4R_CGarrisonPlan_CopyElement(game::garrison::CGarrisonPlan *dest, const game::garrison::CGarrisonPlan *src)
{
    game::garrison::CGarrisonPlan::CopyElement(dest, src);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0 here (no tail jump to the static body) */
}
