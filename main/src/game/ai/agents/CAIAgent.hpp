/* game/ai/CAIAgent.hpp - CAIAgent (RTTI name, vtable 0x5F5990): the base class of the AI agent family. It is the base
   itself, not a nameless one: the agent family's constructors (CAIScheduler 0x5031B0, CAIAgentEvaluation 0x505440 and
   the 0x5056xx-0x5128xx agents) all call its constructor 0x5030A0 with a name, and their destructors call the body 0x5030F0.
   The base's own virtual slots are 0 (the deleting destructor), 1 (pure: _purecall, each agent defines it), 2 (a no-op),
   3 (Load) and 4 (Save); the agents override 0, 1, 3 and 4 and inherit 2. The links of the scheduler's child list (parent,
   previous, next, sort keys) are fields of the base, so a child of the scheduler is always a CAIAgent (CAIScheduler,
   CAIScheduler.hpp, owns the list). Namespace game::ai. */
#ifndef S4R_CAIAGENT_HPP
#define S4R_CAIAGENT_HPP

#include "msvc6.h"

namespace io::stream {
class CMemStream;
}

namespace game::ai::agents {
class CAIScheduler;

class CAIAgent {
public:
    const void     *vtable;          /* +0x00: 0x5F5990 (set by the constructor and the destructor body) */
    uint32_t        key1;            /* +0x04: the first sort key of the scheduler's list (SetKey, InsertSorted); Save writes it */
    uint32_t        reserved08[2];   /* +0x08, +0x0C: zeroed by the constructor, not read by the base */
    uint32_t        key2;            /* +0x10: the second sort key, compared when key1 is equal */
    CAIScheduler   *parent;          /* +0x14: the scheduler whose list holds this agent (null: not on a list) */
    CAIAgent       *prev;            /* +0x18: the previous agent of the list */
    CAIAgent       *next;            /* +0x1C: the next agent of the list */
    const char     *name;            /* +0x20: the name given to the constructor (the scheduler's is "Scheduler", the evaluation's "player evaluation") */

    /* the base's functions; the hook thunks S4R_CAIAgent_* below call these */
    CAIAgent *Construct(const char *nm);     /* 0x5030A0 (ret 4) */
    CAIAgent *DeletingDtor(uint32_t flags);  /* 0x5030D0 (slot 0, ret 4) */
    void DtorBody();                         /* 0x5030F0 (ret 0) */
    void Virtual2(uint32_t arg);             /* 0x501B50 (slot 2, ret 4, no-op) */
    void Load(io::stream::CMemStream &stream);                 /* 0x503110 (slot 3, ret 8) */
    void Save(io::stream::CMemStream &stream);                 /* 0x503160 (slot 4, ret 8) */
    /* virtual dispatch of slot 1 (the Tick of the agents and of the scheduler; the base has no body there). Thiscall, two
       stack arguments (now, budget); ret 8; returns the result word (the scheduler's Tick returns nothing). */
    uint32_t CallTick(uint32_t now, uint32_t budget) {
        return reinterpret_cast<uint32_t (CC_THISCALL *)(void *, uint32_t, uint32_t)>(VFUNC(this, 1))(this, now, budget);
    }
    /* 0x504630 (thiscall, one stack argument; ret 4): stores the owner pointer in the dword right after the base (the owner of
       the derived agents is at +0x24, and the base is 0x24 bytes). Used by RegisterAgent of the sector AIs. */
    void SetOwner(void *owner);
};
}

static_assert(offsetof(game::ai::agents::CAIAgent, vtable) == 0x00, "CAIAgent layout");
static_assert(offsetof(game::ai::agents::CAIAgent, key1) == 0x04, "CAIAgent layout");
static_assert(offsetof(game::ai::agents::CAIAgent, key2) == 0x10, "CAIAgent layout");
static_assert(offsetof(game::ai::agents::CAIAgent, parent) == 0x14, "CAIAgent layout");
static_assert(offsetof(game::ai::agents::CAIAgent, prev) == 0x18, "CAIAgent layout");
static_assert(offsetof(game::ai::agents::CAIAgent, next) == 0x1C, "CAIAgent layout");
static_assert(offsetof(game::ai::agents::CAIAgent, name) == 0x20, "CAIAgent layout");
static_assert(sizeof(game::ai::agents::CAIAgent) == 0x24, "CAIAgent layout");

/* hook entry points (the rebuilt code of CAIAgent.cpp; thiscall unless noted) */
game::ai::agents::CAIAgent *CC_THISCALL S4R_CAIAgent_Ctor(game::ai::agents::CAIAgent *self, const char *name); /* 0x5030A0 (ret 4) */
game::ai::agents::CAIAgent *CC_THISCALL S4R_CAIAgentNormalSector_Ctor_505F10(game::ai::agents::CAIAgent *self); /* 0x505F10 (thiscall, no arguments; ret 0; CAIAgentNormalSector.cpp) */
game::ai::agents::CAIAgent *CC_THISCALL S4R_CAIAgent_DeletingDtor(game::ai::agents::CAIAgent *self, uint32_t flags); /* 0x5030D0 (slot 0, ret 4) */
void CC_THISCALL S4R_CAIAgent_DtorBody(game::ai::agents::CAIAgent *self);                  /* 0x5030F0 (ret 0) */
void CC_THISCALL S4R_CAIAgent_Virtual2(game::ai::agents::CAIAgent *self, uint32_t arg);    /* 0x501B50 (slot 2, ret 4, no-op) */
void CC_STDCALL S4R_CAIAgent_Load(game::ai::agents::CAIAgent *self, io::stream::CMemStream *stream);         /* 0x503110 (slot 3, ret 8) */
void CC_STDCALL S4R_CAIAgent_Save(game::ai::agents::CAIAgent *self, io::stream::CMemStream *stream);         /* 0x503160 (slot 4, ret 8) */
void CC_THISCALL S4R_CAIAgent_SetOwner(game::ai::agents::CAIAgent *self, void *owner);                       /* 0x504630 (thiscall, ret 4) */

#endif
