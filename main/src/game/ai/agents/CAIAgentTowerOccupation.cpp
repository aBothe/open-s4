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
#include "game/ai/agents/CAIAgentTowerOccupation.hpp"

using game::ai::agents::CAIAgentTowerOccupation;

namespace game::ai::agents {
/* an entry of the owner's tower list (the owner at +0xA14 holds its head). Guess from the walk of the tick: the word at +0
   is the entry's id, the word at +2 its count (the key of the lookup 0x508400), the next entry at +0x10. */
struct SAITowerEntry {
    uint16_t        id;              /* +0x00 */
    uint16_t        count;           /* +0x02 */
    uint8_t         reserved04[0x0C];/* +0x04 to +0x0F: not read by the tick */
    SAITowerEntry  *next;            /* +0x10 */
};
}

static_assert(offsetof(game::ai::agents::SAITowerEntry, id) == 0x00, "SAITowerEntry layout");
static_assert(offsetof(game::ai::agents::SAITowerEntry, count) == 0x02, "SAITowerEntry layout");
static_assert(offsetof(game::ai::agents::SAITowerEntry, next) == 0x10, "SAITowerEntry layout");

using game::ai::agents::SAITowerEntry;

#define AI_TOWER_OWNER_LIST 0xA14   /* the owner's head of the tower list (offset in the AI player object) */

/* 0x508400 (ret 0, cdecl: the count and 0): the entry for a count from the global table at 0x738A4C; not rebuilt */
#define FUN_00508400_TowerLookup ((SAITowerEntry *(CC_CDECL *)(uint32_t count, uint32_t zero))0x00508400)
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
   visited: an entry with a count (the key) is looked up (0x508400), and the owner is told the entry's id (0x510440)
   unless the found entry's word at +2 is equal to the id. The result is 0 when the list is not empty. The two stack
   arguments are not read by the original.
   Suspicious comparison kept (BUGS.md 110): the test compares the found entry's word at +2 with the visited entry's word at +0
   (the id); the intent was not checked. */
uint32_t CAIAgentTowerOccupation::Tick(uint32_t arg1, uint32_t arg2)
{
    (void)arg1;
    (void)arg2;
    uint8_t *owner = static_cast<uint8_t *>(this->owner);
    SAITowerEntry *node = *reinterpret_cast<SAITowerEntry **>(owner + AI_TOWER_OWNER_LIST);
    if (!node)
        return 0x20;
    while (node) {
        SAITowerEntry *next = node->next;
        uint32_t id = node->id;
        bool skip = false;
        if (node->count != 0) {
            SAITowerEntry *found = FUN_00508400_TowerLookup(node->count, 0);
            skip = found && found->count == id;
        }
        if (!skip)
            FUN_00510440_TowerNotify(owner, id);
        node = next;
    }
    return 0;
}
} /* namespace game::ai::agents */

/* hook entry points: thin thunks to the members */
void CC_THISCALL S4R_CAIAgentTowerOccupation_DtorBody(CAIAgentTowerOccupation *self) { self->DtorBody(); }
CAIAgentTowerOccupation *CC_THISCALL S4R_CAIAgentTowerOccupation_DeletingDtor(CAIAgentTowerOccupation *self, uint32_t flags) { return self->DeletingDtor(flags); }
uint32_t CC_THISCALL S4R_CAIAgentTowerOccupation_Tick(CAIAgentTowerOccupation *self, uint32_t arg1, uint32_t arg2) { return self->Tick(arg1, arg2); }
