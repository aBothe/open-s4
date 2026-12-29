/**
 * @file CAIAgentDarkTribeShamans.cpp
 * @brief CAIAgentDarkTribeShamans
 * @details
 *   `src/game/ai/CAIAgentDarkTribeShamans.cpp` (with `CAIAgentDarkTribeShamans.hpp`)
 *   the Dark Tribe's shamans agent (vtable 0x5F71F0). Constructor inline in 0x511040 (store at 0x5110F9). Rebuilt: the deleting destructor (0x511450), the body (0x511470) and the tick (slot 1, 0x504E10: the list at owner+0xE0; a draw (flagsStamp + 200) for the nodes with the kind bits 0x10 and no bit 0x4000000; the position pair through 0x514A30 and 0x511B50 with 15 and 120; the order (slot 8) with 1). Kept as calls: 0x514A30, 0x511B50. Load and Save are the base's. Checked: build, checkrets, the seed check (84 of 84), in game: Romans 1 (1269 of 1269), Dark Tribe mission 2 (`dark02.map`): the tick runs (hit log); the order was not reached in 25 s (not run).
 */

/*
 * CAIAgentDarkTribeShamans.cpp - CAIAgentDarkTribeShamans (CAIAgentDarkTribeShamans.hpp), the shamans agent of the Dark
 * Tribe's AI (vtable 0x5F71F0). Rebuilt: the deleting destructor (0x511450), the body (0x511470) and the tick (slot 1, 0x504E10).
 * The constructor is inline in 0x511040 (original), so it is not rebuilt.
 *
 * The tick (0x504E10, ret 8; arg1 is the game time T) walks the owner's list at +0xE0. A node with no count (+0xC, not above
 * 0) gets slot 2 with 1. Otherwise the node is skipped when its mode (flags >> 4 & 0xFF) is 3 or 9, or its flag 0x20000000 is
 * set. Unless the flag 0x4000000 is set or the flags' 0xFF0 part is not 0x10, the node draws (the generator's bits 16..24
 * masked with 0x1FF) and is skipped when flagsStamp + draw + 0xC8 is above T. A node that is not skipped clears its flag
 * 0x4000000, gets its position (0x514A30), is assigned the position pair (0x511B50 with 15 and 120) and is ordered (slot 8)
 * with (1, packed pair, 0).
 */
#include "s4.h"
#include "game/ai/sectors/CAIDarkTribeSectorAI.hpp"
#include "game/ai/AIConstants.hpp"
#include "game/ai/agents/CAIAgent.hpp"
#include "game/ai/darktribe/CAIAgentDarkTribeShamans.hpp"
#include "game/ai/taskforce/CAITaskForce.hpp"
#include "game/ai/taskforce/CAITaskForce.hpp"

using game::ai::agents::CAIAgent;
using game::ai::darktribe::CAIAgentDarkTribeShamans;
using game::ai::taskforce::CAITaskForce;

namespace game::ai::darktribe {

#define AI_DT_SHAMANS_MODE_SHIFT 4             /* the mode is (flags >> 4) & 0xFF */
#define AI_DT_SHAMANS_FLAG_BUSY  0x20000000    /* the node is not used (flag at +0x38) */
#define AI_DT_SHAMANS_FLAG_WAIT  0x4000000     /* the node waits: its draw is not taken and the flag is cleared */
#define AI_DT_SHAMANS_MASK_FLAGS 0xFF0         /* the kind bits of the flags (0x10 draws) */
#define AI_DT_SHAMANS_KIND       0x10
#define AI_DT_SHAMANS_DRAW_MASK  0x1FF         /* the draw: bits 16 to 24 of the seed */
#define AI_DT_SHAMANS_DRAW_BASE  0xC8          /* 200: added to flagsStamp with the draw */

/* 0x511470 (ret 0): the body. The original jumps to the base body (0x5030F0); the same call here. */
CAIAgentDarkTribeShamans::~CAIAgentDarkTribeShamans()
{
}

/* 0x511450 (ret 4): the deleting destructor (slot 0): the body, then the free (0x5AFEF6) when the flag's bit 0 is set. */

/* 0x504E10 (slot 1, ret 8, thiscall; arg1 is the game time T, budget is not read). Returns 0 (see the header). */
uint32_t CAIAgentDarkTribeShamans::Tick(uint32_t time, uint32_t budget)
{
    (void)budget;
    game::ai::sectors::CAIDarkTribeSectorAI *owner = this->owner;
    CAITaskForce *node = owner->group.lists[7];
    while (node != nullptr) {
        CAITaskForce *next = node->listNext;
        if (node->childCount <= 0) {
            node->CallScalarDtor(1);
        } else {
            uint32_t flags = node->flags;
            uint32_t mode = (flags >> AI_DT_SHAMANS_MODE_SHIFT) & 0xFF;
            bool skip = (mode == 3 || mode == 9 || (flags & AI_DT_SHAMANS_FLAG_BUSY) != 0);
            if (!skip && !(flags & AI_DT_SHAMANS_FLAG_WAIT) && (flags & AI_DT_SHAMANS_MASK_FLAGS) == AI_DT_SHAMANS_KIND) {
                uint32_t d = AIDrawBits(AI_DT_SHAMANS_DRAW_MASK);
                if (static_cast<uint32_t>(node->flagsStamp + d + AI_DT_SHAMANS_DRAW_BASE) > time)
                    skip = true;
            }
            if (!skip) {
                node->flags = node->flags & ~AI_DT_SHAMANS_FLAG_WAIT;
                game::map::CellCoord at = {0, 0};
                if (S4R_CAITaskForce_FirstMemberPosition(node, &at.x, reinterpret_cast<int32_t *>(&at.y))) {
                    if (owner->FindAssignPosition(&at.x, &at.y, 15, 120)) {
                        uint32_t packed = static_cast<uint32_t>(static_cast<int>(at.Packed()));
                        node->CallSlot8(1, packed, 0);
                    }
                }
            }
        }
        node = next;
    }
    return 0;
}

} /* namespace game::ai::darktribe */

/* the hook thunks: the entry points keep their names and calling conventions and call the members */


uint32_t CC_THISCALL S4R_CAIAgentDarkTribeShamans_Tick(CAIAgentDarkTribeShamans *self, uint32_t time, uint32_t budget)
{
    return self->CAIAgentDarkTribeShamans::Tick(time, budget);
}

/* hook entry points (thin thunks; the members are called qualified) */
void CC_THISCALL S4R_CAIAgentDarkTribeShamans_DtorBody(game::ai::darktribe::CAIAgentDarkTribeShamans *self)
{
    self->game::ai::darktribe::CAIAgentDarkTribeShamans::~CAIAgentDarkTribeShamans();
    S4R_NO_TAIL_JUMP();
}
game::ai::darktribe::CAIAgentDarkTribeShamans *CC_THISCALL S4R_CAIAgentDarkTribeShamans_DeletingDtor(game::ai::darktribe::CAIAgentDarkTribeShamans *self, uint32_t flags)
{
    self->game::ai::darktribe::CAIAgentDarkTribeShamans::~CAIAgentDarkTribeShamans();
    if (flags & 1)
        game_delete(self);
    return self;
}
