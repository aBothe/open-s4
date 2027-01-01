/**
 * @file CAISectorAI_TakeNode.cpp
 * @brief CAISectorAI::TakeNode (0x510CD0): takes the nearest member of a reservoir for a squad node.
 * @details
 *   Thiscall on the sector AI, four stack arguments (the node, value, kind, limit), ret 0x10. Returns the id taken (eax), or 0.
 *   The reservoir is items[kind]; its child list is walked through the link at +0x10 and each member's id is its word at +0.
 *   The member's packed position (0x5082E0) gives the difference to value (x in the low word, y in the high word, signed).
 *   A distance (0x5080A0) of 8 or less takes that member at once: AddCandidate (0x514870, mode 0) on the node, and its id is
 *   returned, without the limit check. Otherwise the smallest distance above 8 is kept (the first on a tie; the start is 9999),
 *   and after the scan it is taken when it is not above the limit and a member was found.
 *   Callers: GiveNodeTarget (0x510E90) and the Dark Tribe squad code, which read the result.
 *   The packed-position helper and the distance are the rebuilt ones (AIObjectTable.cpp, AIMapCells.cpp).
 */

#include "msvc6.h"
#include "game/ai/sectors/CAISectorAI.hpp"
#include "game/ai/taskforce/CAITaskForce.hpp"
#include "game/ai/taskforce/CAITaskForceMember.hpp"
#include "game/ai/AIMapCells.hpp"
#include "game/ai/AIObjectTable.hpp"

namespace game::ai::sectors {

/* 0x510CD0 (thiscall, four stack arguments: node, value, kind, limit; ret 0x10). See the file comment. */
uint32_t CAISectorAI::TakeNode(void *node, uint32_t value, uint32_t kind, int32_t limit)
{
    taskforce::CAITaskForce *reservoir = items[kind];
    if (reservoir == nullptr)
        return 0;

    const int32_t x = static_cast<int32_t>(value & 0xFFFFu);
    const int32_t y = static_cast<int32_t>(value) >> 16;
    uint32_t best = 0;
    int32_t minCost = 9999;
    for (taskforce::CAITaskForceMember *member = reservoir->childHead; member != nullptr; member = member->next) {
        const uint32_t id = member->id;
        const uint32_t packed = S4R_AIObjectTable_PackedPosition(id);
        const int32_t dx = x - static_cast<int32_t>(packed & 0xFFFFu);
        const int32_t dy = y - (static_cast<int32_t>(packed) >> 16);
        const int32_t cost = S4R_AIMapCell_Distance_5080A0(dx, dy);
        if (cost <= 8) {
            /* a near member is taken at once: the id of this member, not of the best so far */
            static_cast<taskforce::CAITaskForce *>(node)->AddCandidate(id, 0);
            return id;
        }
        if (cost < minCost) {
            minCost = cost;
            best = id;
        }
    }
    if (minCost <= limit && best != 0) {
        static_cast<taskforce::CAITaskForce *>(node)->AddCandidate(best, 0);
        return best;
    }
    return 0;
}

} /* namespace game::ai::sectors */

/* 0x510CD0: thunk to CAISectorAI::TakeNode (thiscall, four stack arguments, ret 0x10) */
uint32_t CC_THISCALL S4R_CAISectorAI_TakeNode(game::ai::sectors::CAISectorAI *self, void *node, uint32_t value, uint32_t kind, int32_t limit)
{
    const uint32_t result = self->TakeNode(node, value, kind, limit);
    S4R_NO_TAIL_JUMP();
    return result;
}
