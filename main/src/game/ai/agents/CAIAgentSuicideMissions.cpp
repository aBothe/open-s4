/**
 * @file CAIAgentSuicideMissions.cpp
 * @brief CAIAgentSuicideMissions
 * @details
 *   `src/game/ai/CAIAgentSuicideMissions.cpp` (with `CAIAgentSuicideMissions.hpp`)
 *   the suicide missions agent (vtable 0x5F7384), constructed inline by the owner's constructor 0x512650 (original). Rebuilt: the deleting destructor (0x512BA0), the body (0x512BC0) and the tick (slot 1, 0x5064D0: the owner's mission list, the owner-side calls 0x513CC0 and 0x513E90 and the node's virtual slots 2 and 8 stay original). Load and Save are the base's. Checked (2026-12-10, code and build only; no game run since the coordinator's stop): checkrets 0 mismatches of 1184 hooks; the Romans 1 seed trace identical with the family's 26 hooks left out (7 of 7 lines). The tick ran once in a Romans 1 start (temporary hit log, removed); which branch it took was not logged (the owner's count at +0x9C may make it the early return). Not run: the destructor (no object is deleted), the other branches.
 */

/*
 * CAIAgentSuicideMissions.cpp - CAIAgentSuicideMissions (CAIAgentSuicideMissions.hpp), the suicide missions agent (vtable
 * 0x5F7384). Rebuilt: the deleting destructor (0x512BA0), the body (0x512BC0, a jump to the base body) and the tick (slot 1,
 * 0x5064D0). The constructor is inline in the owner's constructor (original). The owner-side and node calls of the tick
 * stay original (their classes are not rebuilt).
 */
#include "s4.h"
#include "game/ai/agents/CAIAgent.hpp"
#include "game/ai/agents/CAIAgentSuicideMissions.hpp"
#include "game/ai/sectors/CAINormalSectorAI.hpp"
#include "game/ai/taskforce/CAITaskForce.hpp"

using game::ai::agents::CAIAgentSuicideMissions;




/* 0x513CC0 (ret 4, thiscall: this = the owner, one argument: the entry; returns a signed value); not rebuilt */
#define FUN_00513CC0_MissionCheck ((int (CC_THISCALL *)(void *owner, void *node))0x00513CC0)
/* 0x513E90 (ret 4, thiscall: this = the owner, one argument: the entry); not rebuilt */
#define FUN_00513E90_MissionDrop  ((void (CC_THISCALL *)(void *owner, void *node))0x00513E90)

namespace game::ai::agents {
/* 0x512BC0 (ret 0): the body. The original jumps to the base body (0x5030F0). */
void CAIAgentSuicideMissions::DtorBody()
{
    CAIAgent::DtorBody();
}

/* 0x512BA0 (ret 4): the deleting destructor (slot 0): the body, then the free (0x5AFEF6) when the flag's bit 0 is set. */
CAIAgentSuicideMissions *CAIAgentSuicideMissions::DeletingDtor(uint32_t flags)
{
    DtorBody();
    if (flags & 1)
        game_delete(this);
    return this;
}

/* 0x5064D0 (ret 8): slot 1, the tick (the first argument is the time: it is compared with the entries' times). If the
   owner has no missions (its count at +0x9C is 0), the result is the agent's reserved word at +0x08 times 0xA000, with
   bit 0 set. Otherwise every entry of the owner's list whose type is 4 is handled: an entry with a count is checked
   (0x513CC0) and, when the check is positive, given the virtual call of slot 8 (4, the check result, 0) unless the
   entry's flags and target match and its time is less than 1000 ticks old; a negative check drops the entry (0x513E90);
   an entry without a count gets the virtual call of slot 2 (1). The result is 0 then. */
uint32_t CAIAgentSuicideMissions::Tick(uint32_t now, uint32_t arg2)
{
    (void)arg2;
    game::ai::sectors::CAINormalSectorAI &owner = *this->owner;
    if (owner.group.subtypeCounts[4] == 0)
        return ((this->reserved08[0] * 5u) << 13) | 1u;
    game::ai::taskforce::CAITaskForce *node = owner.group.lists[2];
    while (node) {
        game::ai::taskforce::CAITaskForce *next = node->listNext;
        if (node->subtype == 4) {
            if (node->childCount != 0) {
                int check = FUN_00513CC0_MissionCheck(&owner, node);
                if (check > 0) {
                    bool skip = (node->flags & 0xFF0u) == 0x40u && node->objectId == static_cast<uint32_t>(check) &&
                                !(node->flags & 0x4000000u) && now < node->flagsStamp + 1000u;
                    if (!skip)
                        ((void (CC_THISCALL *)(void *, uint32_t, uint32_t, uint32_t))VFUNC(node, 8))(node, 4, static_cast<uint32_t>(check), 0);
                } else {
                    FUN_00513E90_MissionDrop(&owner, node);
                }
            } else {
                ((void (CC_THISCALL *)(void *, uint32_t))VFUNC(node, 2))(node, 1);
            }
        }
        node = next;
    }
    return 0;
}
} /* namespace game::ai::agents */

/* hook entry points: thin thunks to the members */
void CC_THISCALL S4R_CAIAgentSuicideMissions_DtorBody(CAIAgentSuicideMissions *self) { self->DtorBody(); }
CAIAgentSuicideMissions *CC_THISCALL S4R_CAIAgentSuicideMissions_DeletingDtor(CAIAgentSuicideMissions *self, uint32_t flags) { return self->DeletingDtor(flags); }
uint32_t CC_THISCALL S4R_CAIAgentSuicideMissions_Tick(CAIAgentSuicideMissions *self, uint32_t now, uint32_t arg2) { return self->Tick(now, arg2); }
