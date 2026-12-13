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
