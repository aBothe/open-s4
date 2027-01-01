/**
 * @file CAIAgentTowerOccupation.cpp
 * @brief CAIAgentTowerOccupation
 * @details
 *   `src/game/ai/CAIAgentTowerOccupation.cpp` (with `CAIAgentTowerOccupation.hpp`)
 *   the tower occupation agent (vtable 0x5F7354), constructed inline by 0x512650 (original). Rebuilt: the deleting destructor (0x512B70), the body (0x512B90) and the tick (slot 1, 0x506460: the owner's tower list, the owner-side calls 0x508400 (a table lookup), 0x510440 stay original; the suspicious comparison is kept, BUGS.md 110). Load and Save are the base's. Checked (code and build only): the tick ran once in a Romans 1 start (temporary hit log, removed); a mutation of the return value (0x20 for a non-empty list) changed no seed line, so the seed does not see the return value. Not run: the destructor, the other branches.
 */

/*
 * CAIAgentTowerOccupation.cpp - CAIAgentTowerOccupation (CAIAgentTowerOccupation.hpp), the tower occupation agent (vtable
 * 0x5F7354). Rebuilt: the deleting destructor (0x512B70), the body (0x512B90, a jump to the base body) and the tick (slot 1,
 * 0x506460). The constructor is inline in the owner's constructor (original). The owner-side calls of the tick stay original.
 */
#include "msvc6.h"
#include "msvc6_heap.h"
#include "game/ai/agents/CAIAgent.hpp"
#include "game/ai/sectors/CAINormalSectorAI.hpp"
#include "game/ai/agents/CAIAgentTowerOccupation.hpp"
#include "game/ai/taskforce/CAITaskForceMember.hpp"
#include "game/ai/AIObjectTable.hpp"

using game::ai::agents::CAIAgentTowerOccupation;

using game::ai::taskforce::CAITaskForceMember;



namespace game::ai::agents {
/* 0x512B90 (ret 0): the body. The original jumps to the base body (0x5030F0). */
CAIAgentTowerOccupation::~CAIAgentTowerOccupation()
{
}

/* 0x512B70 (ret 4): the deleting destructor (slot 0): the body, then the free (0x5AFEF6) when the flag's bit 0 is set. */

/* 0x506460 (ret 8): slot 1, the tick. If the owner's tower list is empty, the result is 0x20; otherwise every entry is
   visited, and the owner is told the member's id (0x510440) unless the record (0x508400) of the member's pairedId has the
   member's id in its own pairedId. The result is 0 when the list is not empty. The two stack
   arguments are not read by the original.
   bug of the original kept (suspected): the comparison needs a pairing in both directions, but the only writer of pairedId
   found so far (the intruder scan) writes one direction. The intent is not decided (BUGS.md 110). */
uint32_t CAIAgentTowerOccupation::Tick(uint32_t now, uint32_t budget)
{
    (void)now;
    (void)budget;
    game::ai::sectors::CAINormalSectorAI &owner = *this->owner;
    CAITaskForceMember *node = owner.towers.TaskForce().childHead;
    if (!node)
        return 0x20;
    while (node) {
        CAITaskForceMember *next = node->next;
        uint32_t id = node->id;
        bool skip = false;
        if (node->pairedId != 0) {
            CAITaskForceMember *found = S4R_AIObjectTable_AttachRecord(node->pairedId, 0);
            skip = found && found->pairedId == id;
        }
        if (!skip)
            owner.NotifyItemOfKind(id);
        node = next;
    }
    return 0;
}
} /* namespace game::ai::agents */

/* hook entry points: thin thunks to the members */
uint32_t CC_THISCALL S4R_CAIAgentTowerOccupation_Tick(CAIAgentTowerOccupation *self, uint32_t now, uint32_t budget) { return self->CAIAgentTowerOccupation::Tick(now, budget); }

/* hook entry points (thin thunks; the members are called qualified) */
void CC_THISCALL S4R_CAIAgentTowerOccupation_DtorBody(game::ai::agents::CAIAgentTowerOccupation *self)
{
    self->game::ai::agents::CAIAgentTowerOccupation::~CAIAgentTowerOccupation();
    S4R_NO_TAIL_JUMP();
}
game::ai::agents::CAIAgentTowerOccupation *CC_THISCALL S4R_CAIAgentTowerOccupation_DeletingDtor(game::ai::agents::CAIAgentTowerOccupation *self, uint32_t flags)
{
    self->game::ai::agents::CAIAgentTowerOccupation::~CAIAgentTowerOccupation();
    if (flags & 1)
        game_delete(self);
    return self;
}
