/**
 * @file CAISectorAI_NotifyChain.cpp
 * @brief CAISectorAI::NotifyChain (0x510C90), thiscall, one stack argument, ret 4; namespace game::ai::sectors.
 */
#include "msvc6.h"
#include "game/ai/AIObjectTable.hpp"
#include "game/ai/sectors/CAISectorAI.hpp"
#include "game/ai/taskforce/CAITaskForce.hpp"
#include "game/ai/taskforce/CAITaskForceMember.hpp"

namespace game::ai::sectors {

/* 0x510C90 (thiscall, one stack argument, the head node of an item chain; ret 4): NotifyChain. The first node is the one at
   +0x10 of the argument; each node has the object id word at +0 and the next node at +0x10. For every node the original calls
   NotifyItem(id, KindNibble(id)) on this, then goes on to the next node until there is none. Returns 0. */
uint32_t CAISectorAI::NotifyChain(const taskforce::CAITaskForce *head)
{
    const taskforce::CAITaskForceMember *node = head->childHead;
    if (node == nullptr)
        return 0;
    do {
        const taskforce::CAITaskForceMember *next = node->next;
        const uint32_t id = node->id;
        NotifyItem(id, S4R_AIObjectTable_KindNibble(id));
        node = next;
    } while (node != nullptr);
    return 0;
}

} /* namespace game::ai::sectors */

uint32_t CC_THISCALL S4R_CAISectorAI_NotifyChain(game::ai::sectors::CAISectorAI *self, const void *head)
{
    const uint32_t result = self->NotifyChain(static_cast<const game::ai::taskforce::CAITaskForce *>(head));
    S4R_NO_TAIL_JUMP();
    return result;
}
