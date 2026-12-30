/* game/EventStateMachine.hpp - game::EventStateMachine, the state machine that maps (state, event) to a handler and a next
   state (built by 0x59B810, cleared by 0x59B8B0, fed by 0x59B920 and 0x59BAB0). CInputProcessor (+0x08) and CGameHost
   (+0x0C, its send target) own one each. The name is a guess; the machine has no RTTI. 0x1C bytes. */
#ifndef S4R_GAME_EVENTSTATEMACHINE_HPP
#define S4R_GAME_EVENTSTATEMACHINE_HPP

#include "IEventHandler.hpp"
#include "msvc6.h"
#include "msvc6_list.h"

namespace game {

class EventStateMachine {
public:
    /* one row of the hash table (handlerIndex -1: the row is free) */
    struct Transition {
        uint32_t state;        /* +0x00: the state the row belongs to */
        uint32_t nextState;    /* +0x04: the state after the handler ran */
        int32_t  event;        /* +0x08: the event type */
        int32_t  handlerIndex; /* +0x0C: the index in the owner's handler table */
    };

    /* a pending event */
    struct Record {
        uint32_t type;     /* +0x00 */
        uint32_t argument; /* +0x04: the handler's argument */
    };

    uint32_t             capacity;    /* +0x00: the number of rows of the table */
    Transition          *transitions; /* +0x04 */
    uint32_t             state;       /* +0x08: the current state */
    msvc6::List<Record *> pending;    /* +0x0C: the pending events (the allocator byte is the low byte of capacity) */
    IEventHandler       *owner;       /* +0x18: its handler table holds the handlers (entry 0 handles unknown events) */
};

static_assert(sizeof(EventStateMachine::Transition) == 0x10, "EventStateMachine::Transition is 0x10 bytes");
static_assert(sizeof(EventStateMachine::Record) == 8, "EventStateMachine::Record is 8 bytes");
static_assert(offsetof(EventStateMachine, transitions) == 0x04, "EventStateMachine::transitions");
static_assert(offsetof(EventStateMachine, state) == 0x08, "EventStateMachine::state");
static_assert(offsetof(EventStateMachine, pending) == 0x0C, "EventStateMachine::pending");
static_assert(offsetof(EventStateMachine, owner) == 0x18, "EventStateMachine::owner");
static_assert(sizeof(EventStateMachine) == 0x1C, "EventStateMachine is 0x1C bytes");

}

#endif
