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

using game::ai::agents::CAIAgentSuicideMissions;

namespace game::ai::agents {
/* an entry of the owner's mission list (the owner at +0xCC holds its head, the owner's count at +0x9C). The fields are
   the ones the tick reads (the entry's class is not rebuilt; the calls on it are virtual). */
struct SAIMissionNode {
    const void     *vtable;          /* +0x00: the entry's vtable (the virtual calls, slots 2 and 8, are not rebuilt) */
    uint32_t        reserved04;      /* +0x04 */
    uint32_t        type;            /* +0x08: the kind of the entry; the tick handles 4 only */
    uint32_t        count;           /* +0x0C: a count (0: the entry gets the slot-2 call) */
    uint8_t         reserved10[0x14];/* +0x10 to +0x23 */
    SAIMissionNode *next;            /* +0x24: the next entry of the list */
    uint8_t         reserved28[0x10];/* +0x28 to +0x37 */
    uint32_t        flags;           /* +0x38: a flag word (mask 0xFF0 and bit 0x4000000 are read) */
    uint32_t        target;          /* +0x3C: compared with the result of 0x513CC0 */
    uint32_t        reserved40;      /* +0x40 */
    uint32_t        time;            /* +0x44: the time of the entry (the tick waits 1000 after it) */
};
}

static_assert(offsetof(game::ai::agents::SAIMissionNode, vtable) == 0x00, "SAIMissionNode layout");
static_assert(offsetof(game::ai::agents::SAIMissionNode, type) == 0x08, "SAIMissionNode layout");
static_assert(offsetof(game::ai::agents::SAIMissionNode, count) == 0x0C, "SAIMissionNode layout");
static_assert(offsetof(game::ai::agents::SAIMissionNode, next) == 0x24, "SAIMissionNode layout");
static_assert(offsetof(game::ai::agents::SAIMissionNode, flags) == 0x38, "SAIMissionNode layout");
static_assert(offsetof(game::ai::agents::SAIMissionNode, target) == 0x3C, "SAIMissionNode layout");
static_assert(offsetof(game::ai::agents::SAIMissionNode, time) == 0x44, "SAIMissionNode layout");

using game::ai::agents::SAIMissionNode;

#define AI_MISSION_OWNER_COUNT 0x9C   /* the owner's count of missions (the tick's early return when it is 0) */
#define AI_MISSION_OWNER_LIST  0xCC   /* the owner's head of the mission list */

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
    uint8_t *owner = static_cast<uint8_t *>(this->owner);
    if (*reinterpret_cast<uint32_t *>(owner + AI_MISSION_OWNER_COUNT) == 0)
        return ((this->reserved08[0] * 5u) << 13) | 1u;
    SAIMissionNode *node = *reinterpret_cast<SAIMissionNode **>(owner + AI_MISSION_OWNER_LIST);
    while (node) {
        SAIMissionNode *next = node->next;
        if (node->type == 4) {
            if (node->count != 0) {
                int check = FUN_00513CC0_MissionCheck(owner, node);
                if (check > 0) {
                    bool skip = (node->flags & 0xFF0u) == 0x40u && node->target == static_cast<uint32_t>(check) &&
                                !(node->flags & 0x4000000u) && now < node->time + 1000u;
                    if (!skip)
                        ((void (CC_THISCALL *)(void *, uint32_t, uint32_t, uint32_t))VFUNC(node, 8))(node, 4, static_cast<uint32_t>(check), 0);
                } else {
                    FUN_00513E90_MissionDrop(owner, node);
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
