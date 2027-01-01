/**
 * @file CAIAgentThieves.cpp
 * @brief CAIAgentThieves
 * @details
 *   `src/game/ai/CAIAgentThieves.cpp` (with `CAIAgentThieves.hpp`)
 *   the thieves agent (vtable 0x5F736C), constructed inline by 0x512650 (original). Rebuilt: the deleting destructor (0x512C90), the body (0x512CB0) and the tick (slot 1, 0x506440: the stub that returns 0, kept, see BUGS.md 109). Load and Save are the base's. Checked (code and build only): the tick ran once in a Romans 1 start (temporary hit log, removed); the seed does not see the tick. Not run: the destructor.
 */

/*
 * CAIAgentThieves.cpp - CAIAgentThieves (CAIAgentThieves.hpp), the thieves agent (vtable 0x5F736C). Rebuilt: the deleting
 * destructor (0x512C90) and the body (0x512CB0, a jump to the base body). The constructor is inline in the owner's
 * constructor (original); the tick (slot 1, 0x506440) is the stub that returns 0.
 */
#include "msvc6.h"
#include "msvc6_heap.h"
#include "game/ai/agents/CAIAgent.hpp"
#include "game/ai/agents/CAIAgentThieves.hpp"

using game::ai::agents::CAIAgentThieves;

namespace game::ai::agents {
/* 0x512CB0 (ret 0): the body. The original jumps to the base body (0x5030F0). */
CAIAgentThieves::~CAIAgentThieves()
{
}

/* 0x512C90 (ret 4): the deleting destructor (slot 0): the body, then the free (0x5AFEF6) when the flag's bit 0 is set. */

/* 0x506440 (ret 8): slot 1, the tick. The original is a stub: it returns 0 and does nothing (BUGS.md 109). The two stack
   arguments are not read by the original. */
uint32_t CAIAgentThieves::Tick(uint32_t now, uint32_t budget)
{
    (void)now;
    (void)budget;
    return 0;
}
} /* namespace game::ai::agents */

/* hook entry points: thin thunks to the members */
uint32_t CC_THISCALL S4R_CAIAgentThieves_Tick(CAIAgentThieves *self, uint32_t now, uint32_t budget) { return self->CAIAgentThieves::Tick(now, budget); }

/* hook entry points (thin thunks; the members are called qualified) */
void CC_THISCALL S4R_CAIAgentThieves_DtorBody(game::ai::agents::CAIAgentThieves *self)
{
    self->game::ai::agents::CAIAgentThieves::~CAIAgentThieves();
    S4R_NO_TAIL_JUMP();
}
game::ai::agents::CAIAgentThieves *CC_THISCALL S4R_CAIAgentThieves_DeletingDtor(game::ai::agents::CAIAgentThieves *self, uint32_t flags)
{
    self->game::ai::agents::CAIAgentThieves::~CAIAgentThieves();
    if (flags & 1)
        game_delete(self);
    return self;
}
