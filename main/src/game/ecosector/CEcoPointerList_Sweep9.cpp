/**
 * @file CEcoPointerList_Sweep9.cpp
 * @brief CEcoPointerList::AggregateAt (0x4FE430), the one member of the list that the sweep K=9 found unnamed.
 */
#include "game/ecosector/CEcoPointerList.hpp"
#include "game/ecosector/CEcoTreeNode.hpp"

namespace game::ecosector {

/* 0x4FE430 (thiscall, one stack argument: the index; ret 4): element = At(index); a null element gives 0 (al = 0 as well); otherwise
   the original calls CEcoTreeNode::Aggregate (0x4FDA00, thiscall, ret 0) with ecx = element through its original address and returns
   the eax that call leaves. The result of Aggregate is not read by the original's own code, only passed on. */
uint32_t CEcoPointerList::AggregateAt(int32_t index)
{
    const uint32_t element = At(index);
    if (element == 0)
        return 0;
    return reinterpret_cast<uint32_t(CC_THISCALL *)(void *)>(reinterpret_cast<void *>(&S4R_CEcoTreeNode_Aggregate))(reinterpret_cast<void *>(element));
}

} /* namespace game::ecosector */

/* 0x4FE430: thunk to CEcoPointerList::AggregateAt (thiscall, one stack argument; ret 4; returns eax) */
uint32_t CC_THISCALL S4R_CEcoPointerList_AggregateAt_4FE430(game::ecosector::CEcoPointerList *self, int32_t index)
{
    const uint32_t result = self->AggregateAt(index);
    S4R_NO_TAIL_JUMP();
    return result;
}
