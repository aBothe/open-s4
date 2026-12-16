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
#include "s4.h"
#include "game/ai/agents/CAIAgent.hpp"
#include "game/ai/sectors/CAINormalSectorAI.hpp"
#include "game/ai/agents/CAIAgentTowerOccupation.hpp"
#include "game/ai/taskforce/CAITaskForceMember.hpp"
#include "game/ai/AIObjectTable.hpp"

using game::ai::agents::CAIAgentTowerOccupation;

using game::ai::taskforce::CAITaskForceMember;


/* 0x510440 (ret 4, thiscall: this = the owner, one argument: the id of the entry); not rebuilt */
#define FUN_00510440_TowerNotify ((void (CC_THISCALL *)(void *owner, uint32_t id))0x00510440)

namespace game::ai::agents {
/* 0x512B90 (ret 0): the body. The original jumps to the base body (0x5030F0). */
void CAIAgentTowerOccupation::DtorBody()
{
    CAIAgent::DtorBody();
}

/* 0x512B70 (ret 4): the deleting destructor (slot 0): the body, then the free (0x5AFEF6) when the flag's bit 0 is set. */
CAIAgentTowerOccupation *CAIAgentTowerOccupation::DeletingDtor(uint32_t flags)
{
    DtorBody();
    if (flags & 1)
        game_delete(this);
    return this;
}

/* 0x506460 (ret 8): slot 1, the tick. If the owner's tower list is empty, the result is 0x20; otherwise every entry is
   visited, and the owner is told the member's id (0x510440) unless the record (0x508400) of the member's pairedId has the
   member's id in its own pairedId. The result is 0 when the list is not empty. The two stack
   arguments are not read by the original.
   bug of the original kept (suspected): the comparison needs a pairing in both directions, but the only writer of pairedId
   found so far (the intruder scan) writes one direction. The intent is not decided (BUGS.md 110). */
uint32_t CAIAgentTowerOccupation::Tick(uint32_t arg1, uint32_t arg2)
{
    (void)arg1;
    (void)arg2;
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
            FUN_00510440_TowerNotify(&owner, id);
        node = next;
    }
    return 0;
}
} /* namespace game::ai::agents */

/* hook entry points: thin thunks to the members */
void CC_THISCALL S4R_CAIAgentTowerOccupation_DtorBody(CAIAgentTowerOccupation *self) { self->DtorBody(); }
CAIAgentTowerOccupation *CC_THISCALL S4R_CAIAgentTowerOccupation_DeletingDtor(CAIAgentTowerOccupation *self, uint32_t flags) { return self->DeletingDtor(flags); }
uint32_t CC_THISCALL S4R_CAIAgentTowerOccupation_Tick(CAIAgentTowerOccupation *self, uint32_t arg1, uint32_t arg2) { return self->Tick(arg1, arg2); }
