/**
 * @file CAIAgentGardeners.cpp
 * @brief CAIAgentGardeners (namespace game::ai)
 * @details
 *   the deleting destructor 0x512C00, the body 0x512C20 (jump to 0x5030F0) and the stub tick 0x505800 (slot 1; the same stub as CAIAgentThieves, BUGS 109). The constructor is inline in the owner's constructor (0x512650), so it is not rebuilt.
 */

/*
 * CAIAgentGardeners.cpp - CAIAgentGardeners (CAIAgentGardeners.hpp), the gardeners agent (vtable 0x5F73B4). Rebuilt: the
 * deleting destructor (0x512C00), the body (0x512C20, a jump to the base body) and the tick (slot 1, 0x505800, a stub that
 * returns 0). The constructor is inline in the owner's constructor (original).
 */
#include "msvc6.h"
#include "msvc6_heap.h"
#include "game/ai/agents/CAIAgent.hpp"
#include "game/ai/agents/CAIAgentGardeners.hpp"

using game::ai::agents::CAIAgentGardeners;

namespace game::ai::agents {
/* 0x512C20 (ret 0): the body. The original jumps to the base body (0x5030F0). */
CAIAgentGardeners::~CAIAgentGardeners()
{
}

/* 0x512C00 (ret 4): the deleting destructor (slot 0): the body, then the free (0x5AFEF6) when the flag's bit 0 is set. */

/* 0x505800 (ret 8): slot 1, the tick. The original is a stub: it returns 0 and does nothing. The two stack arguments
   are not read by the original. */
uint32_t CAIAgentGardeners::Tick(uint32_t now, uint32_t budget)
{
    (void)now;
    (void)budget;
    return 0;
}
} /* namespace game::ai::agents */

/* hook entry points: thin thunks to the members */
uint32_t CC_THISCALL S4R_CAIAgentGardeners_Tick(CAIAgentGardeners *self, uint32_t now, uint32_t budget) { return self->CAIAgentGardeners::Tick(now, budget); }

/* hook entry points (thin thunks; the members are called qualified) */
void CC_THISCALL S4R_CAIAgentGardeners_DtorBody(game::ai::agents::CAIAgentGardeners *self)
{
    self->game::ai::agents::CAIAgentGardeners::~CAIAgentGardeners();
    S4R_NO_TAIL_JUMP();
}
game::ai::agents::CAIAgentGardeners *CC_THISCALL S4R_CAIAgentGardeners_DeletingDtor(game::ai::agents::CAIAgentGardeners *self, uint32_t flags)
{
    self->game::ai::agents::CAIAgentGardeners::~CAIAgentGardeners();
    if (flags & 1)
        game_delete(self);
    return self;
}
