/* game/ai/CAIScheduler.hpp - CAIScheduler (RTTI name, vtable 0x5F59A8): a CAIAgent that owns the list of its child agents
   (the scheduler sub-object of CAIMain at +0x30). Its layout: the agent's fields, then the child count (+0x24) and the
   head of the list (+0x28), 0x2C bytes in all. The list is ordered by key1, then key2 (InsertSorted).
   Rebuilt here: the list helpers only (Detach 0x5032E0, Unlink 0x503300, InsertSorted 0x503280, SetKey 0x503370).
   Rebuilt here too: the deleting destructor ScalarDtor (0x5031D0, slot 0), the body DtorBody (0x5031F0: stores 0x5F59A8, then
   ClearChildren, then the agent body), ClearChildren (0x503350) and the tick Tick (0x5033A0, slot 1). The original SEH frame of
   the body is not modelled. Rebuilt too: the constructor Construct (0x5031B0) and Init (0x503240, ret 0x10). */
#ifndef S4R_CAISCHEDULER_HPP
#define S4R_CAISCHEDULER_HPP

#include "msvc6.h"
#include "game/ai/agents/CAIAgent.hpp"

namespace game::ai::agents {
class CAIScheduler : public CAIAgent {
public:
    uint32_t        count;           /* +0x24: the number of agents on the list (Unlink decrements, InsertSorted increments) */
    CAIAgent       *head;            /* +0x28: the first agent of the list (its prev is null) */

    /* the functions; the hook thunks S4R_CAIScheduler_* below call these */
    void Detach(CAIAgent *node);  /* 0x5032E0 (ret 4) */
    void Unlink(CAIAgent *node);  /* 0x503300 (ret 4) */
    void InsertSorted(CAIAgent *node);  /* 0x503280 (ret 4) */
    void SetKey(CAIAgent *node, uint32_t key);  /* 0x503370 (ret 8) */
    /* 0x5031B0 (thiscall, no arguments; ret 0; returns this): the constructor. The agent constructor runs with the name
       "Scheduler" (CAIAgent::Construct, 0x5030A0), then the vtable 0x5F59A8 is stored and count and head are cleared. */
    CAIScheduler *Construct();
    /* 0x503240 (thiscall, a node and three arguments; ret 0x10): the node leaves its parent's list (Detach on node->parent, when it
       has one), gets key1 = 0, reserved08[0] = a, reserved08[1] = b and key2 = c, and is inserted into this list (InsertSorted). */
    void Init(CAIAgent *node, uint32_t a, uint32_t b, uint32_t c);
    void ClearChildren();  /* 0x503350 (ret 0): detaches every child, so the list is empty afterwards */
    void DtorBody();  /* 0x5031F0 (ret 0): stores the scheduler vtable 0x5F59A8, ClearChildren, then the agent body (0x5030F0) */
    CAIScheduler *ScalarDtor(uint32_t flags);  /* 0x5031D0 (slot 0, thiscall, ret 4): DtorBody, then game_delete when bit 0 is set; returns this */
    /* 0x5033A0 (slot 1, thiscall, ret 8): walks the list in key1 order while a child is due (key1 <= now) and affordable (its cost
       reserved08[1] <= budget). Each child's slot 1 is called with (now, budget); its result packs a delay (result >> 12) and units
       (result & 0xFFF). A zero delay becomes reserved08[0] (or 1), zero units become reserved08[1], and units are at least 1.
       The child is unlinked, its key1 is set to now + delay, and it is inserted again. The budget drops by the units (to 0 when
       they are not less than the budget). Returns the packed next due time: ((now << 20) - now + key) << 12 | low, where low is
       the used units capped at 0xFFF (1 when nothing ran), or low | 0xFFFFF000 when the list is empty. Stores the key in key1. */
    uint32_t Tick(uint32_t now, uint32_t budget);
};
}

/* CAIScheduler derives from CAIAgent (data in both), so it is not standard-layout: offsetof is used on purpose here */
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(game::ai::agents::CAIScheduler, count) == 0x24, "CAIScheduler layout");
static_assert(offsetof(game::ai::agents::CAIScheduler, head) == 0x28, "CAIScheduler layout");
#pragma clang diagnostic pop
static_assert(sizeof(game::ai::agents::CAIScheduler) == 0x2C, "CAIScheduler layout");

/* hook entry points (the rebuilt code of CAIScheduler.cpp; thiscall, this = the scheduler) */
void CC_THISCALL S4R_CAIScheduler_Detach(game::ai::agents::CAIScheduler *self, game::ai::agents::CAIAgent *node);            /* 0x5032E0 (ret 4) */
void CC_THISCALL S4R_CAIScheduler_Unlink(game::ai::agents::CAIScheduler *self, game::ai::agents::CAIAgent *node);            /* 0x503300 (ret 4) */
void CC_THISCALL S4R_CAIScheduler_InsertSorted(game::ai::agents::CAIScheduler *self, game::ai::agents::CAIAgent *node);      /* 0x503280 (ret 4) */
void CC_THISCALL S4R_CAIScheduler_SetKey(game::ai::agents::CAIScheduler *self, game::ai::agents::CAIAgent *node, uint32_t key); /* 0x503370 (ret 8) */
void CC_THISCALL S4R_CAIScheduler_ClearChildren(game::ai::agents::CAIScheduler *self);                                        /* 0x503350 (ret 0) */
game::ai::agents::CAIScheduler *CC_THISCALL S4R_CAIScheduler_Construct(game::ai::agents::CAIScheduler *self);                /* 0x5031B0 (ret 0) */
void CC_THISCALL S4R_CAIScheduler_Init(game::ai::agents::CAIScheduler *self, game::ai::agents::CAIAgent *node, uint32_t a, uint32_t b, uint32_t c); /* 0x503240 (ret 0x10) */
void CC_THISCALL S4R_CAIScheduler_DtorBody(game::ai::agents::CAIScheduler *self);                                             /* 0x5031F0 (ret 0) */
uint32_t CC_THISCALL S4R_CAIScheduler_Tick(game::ai::agents::CAIScheduler *self, uint32_t now, uint32_t budget);              /* 0x5033A0 (slot 1, ret 8) */
game::ai::agents::CAIScheduler *CC_THISCALL S4R_CAIScheduler_ScalarDtor(game::ai::agents::CAIScheduler *self, uint32_t flags); /* 0x5031D0 (ret 4) */

#endif
