/* game/ai/CAIAgent.hpp - CAIAgent (RTTI name, vtable 0x5F5990): the base class of the AI agent family. Its constructor is the
   one of every agent (CAIScheduler 0x5031B0, CAIAgentEvaluation 0x505440 and the others call the base with a name). The
   virtual slots, in the exe's order: 0 the deleting destructor (the compiler's, from the virtual destructor), 1 Tick (pure:
   every agent defines it), 2 a no-op (Virtual2), 3 Load and 4 Save. The links of the scheduler's child list (parent,
   previous, next, sort keys) are fields of the base, so a child of the scheduler is always a CAIAgent (CAIScheduler.hpp
   owns the list). The vptr is the compiler's (offset 0). Namespace game::ai. */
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
    uint32_t        key1;            /* +0x04: the first sort key of the scheduler's list (SetKey, InsertSorted); Save writes it */
    uint32_t        reserved08[2];   /* +0x08, +0x0C: zeroed by the constructor, not read by the base */
    uint32_t        key2;            /* +0x10: the second sort key, compared when key1 is equal */
    CAIScheduler   *parent;          /* +0x14: the scheduler whose list holds this agent (null: not on a list) */
    CAIAgent       *prev;            /* +0x18: the previous agent of the list */
    CAIAgent       *next;            /* +0x1C: the next agent of the list */
    const char     *name;            /* +0x20: the name given to the constructor (the scheduler's is "Scheduler", the evaluation's "player evaluation") */

    /* the constructor 0x5030A0 (thiscall, one stack argument: the name; ret 4). Abstract: only the derived classes are built. */
    explicit CAIAgent(const char *agentName);
    /* the destructor body 0x5030F0: leaves the scheduler's list (Detach, 0x5032E0) when the agent is on one. Virtual, so it is
       slot 0; the compiler's deleting variant is the deleting destructor 0x5030D0 (the hook thunks call it qualified). */
    virtual ~CAIAgent();
    /* slot 1: every agent overrides it (no body in the base). Thiscall, two stack arguments (now, budget); ret 8; returns the
       result word that the scheduler reads from eax. */
    virtual uint32_t Tick(uint32_t now, uint32_t budget) = 0;
    /* slot 2 (0x501B50, ret 4): a no-op with one argument (the original is a bare ret 4). Every agent inherits it. */
    virtual void Virtual2(uint32_t arg);
    /* slot 3 (0x503110, ret 8): the load of the agent (stdcall: the agent, the stream). */
    virtual void Load(io::stream::CMemStream &stream);
    /* slot 4 (0x503160, ret 8): the save of the agent (stdcall: the agent, the stream). */
    virtual void Save(io::stream::CMemStream &stream);

    uint32_t CallTick(uint32_t now, uint32_t budget) { return Tick(now, budget); }
    /* 0x504630 (thiscall, one stack argument; ret 4): stores the owner pointer in the dword right after the base (the owner of
       the derived agents is at +0x24, and the base is 0x24 bytes). Used by RegisterAgent of the sector AIs. */
    void SetOwner(void *owner);
};
}

/* CAIAgent is polymorphic (the vptr is the first dword), so offsetof is used on purpose here */
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(game::ai::agents::CAIAgent, key1) == 0x04, "CAIAgent layout");
static_assert(offsetof(game::ai::agents::CAIAgent, key2) == 0x10, "CAIAgent layout");
static_assert(offsetof(game::ai::agents::CAIAgent, parent) == 0x14, "CAIAgent layout");
static_assert(offsetof(game::ai::agents::CAIAgent, prev) == 0x18, "CAIAgent layout");
static_assert(offsetof(game::ai::agents::CAIAgent, next) == 0x1C, "CAIAgent layout");
static_assert(offsetof(game::ai::agents::CAIAgent, name) == 0x20, "CAIAgent layout");
#pragma clang diagnostic pop
static_assert(sizeof(game::ai::agents::CAIAgent) == 0x24, "CAIAgent layout");

/* hook entry points (the rebuilt code of CAIAgent.cpp; thiscall unless noted). They call the base members qualified. */
game::ai::agents::CAIAgent *CC_THISCALL S4R_CAIAgent_DeletingDtor(game::ai::agents::CAIAgent *self, uint32_t flags); /* 0x5030D0 (slot 0, ret 4) */
void CC_THISCALL S4R_CAIAgent_DtorBody(game::ai::agents::CAIAgent *self);                  /* 0x5030F0 (ret 0) */
void CC_THISCALL S4R_CAIAgent_Virtual2(game::ai::agents::CAIAgent *self, uint32_t arg);    /* 0x501B50 (slot 2, ret 4, no-op) */
void CC_STDCALL S4R_CAIAgent_Load(game::ai::agents::CAIAgent *self, io::stream::CMemStream *stream);         /* 0x503110 (slot 3, ret 8) */
void CC_STDCALL S4R_CAIAgent_Save(game::ai::agents::CAIAgent *self, io::stream::CMemStream *stream);         /* 0x503160 (slot 4, ret 8) */
void CC_THISCALL S4R_CAIAgent_SetOwner(game::ai::agents::CAIAgent *self, void *owner);                       /* 0x504630 (thiscall, ret 4) */

#endif
