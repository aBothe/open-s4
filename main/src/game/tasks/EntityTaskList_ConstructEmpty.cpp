/* game/tasks/EntityTaskList_ConstructEmpty.cpp - 0x45A1D0 (cdecl, no arguments; ret 0; returns the sentinel in eax): the constructor of the
 * release list at 0x731DE8 (CSlaveRole::ReleaseList). The allocator byte of the original is the top byte of the entry ecx (`[esp+3]`
 * after its `push ecx`); no code reads it, so it is written as 0 here.
 * A new sentinel node points to itself, the sentinel is stored, and the size is 0. */
#include "msvc6.h"
#include "util/GameHeap.hpp"
#include "game/tasks/EntityTaskList.hpp"
#include "game/roles/settlers/CSlaveRole.hpp"

namespace game::tasks {

EntityTaskNode *EntityTaskList::ConstructEmpty()
{
    allocator = 0;
    EntityTaskNode *const sentinelNode = util::Alloc<EntityTaskNode>();
    sentinelNode->next = sentinelNode;
    sentinelNode->prev = sentinelNode;
    sentinel = sentinelNode;
    size = 0;
    return sentinelNode;
}

} /* namespace game::tasks */

game::tasks::EntityTaskNode *CC_CDECL S4R_CSlaveRole_ConstructReleaseList()
{
    game::tasks::EntityTaskNode *const sentinelNode = game::roles::settlers::CSlaveRole::ReleaseList().ConstructEmpty();
    S4R_NO_TAIL_JUMP();
    return sentinelNode;
}
