/* game/net/CMessageStack.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CMESSAGESTACK_HPP
#define S4R_CMESSAGESTACK_HPP

#include "msvc6.h"
#include "game/net/SMsgNode.hpp"

namespace engine {
struct CEvn_Logic;
}

/* CMessageStack.cpp */

/* A stack of messages of one player (the name is a guess): a std::list in +8 / +0xC */
#define VTBL_CMessageStack ((const void *)EXE_ADDRESS(0x00604214))

namespace game::net {
struct CMessageStack {
    const void *vtable; /* +0x00: VTBL_CMessageStack (RTTI CMsgStack) */
    uint8_t    topByte04; /* +0x04: the top byte of this, stored by Construct (the original reads it from the stack; not used) */
    char       pad05[3];
    SMsgNode  *head;  /* +0x08: the list's head node */
    int        count; /* +0x0C */
    int        state; /* +0x10 */
    uint8_t    flag;  /* +0x14: set for a player taken over by the computer */
    uint32_t   stamp18; /* +0x18: timeGetTime() + delay, set by CMessageStacks::SetTimers (the object is 0x1C bytes) */

    /* 0x57d4b0 (thiscall, no argument; plain ret; returns this): the constructor. Byte +4 gets the top byte of this; the list's
       sentinel node (0x28 bytes, from operator new) points to itself; count 0, flag 0, stamp 0, state -1, the vtable. */
    CMessageStack *Construct();
    /* 0x57d580 (thiscall, one stack argument: the event; ret 4; returns eax = timeGetTime()): a new node (0x28 bytes) goes to the
       end of the list and gets a copy of the event at +8 (0x57C0B0); count goes up; the stamp (+0x18) is the time. */
    uint32_t Append(engine::CEvn_Logic *ev);
    CMessageStack *ScalarDeleting(uint32_t flags); /* 0x57d4f0 (ret 4): slot 0; bit 0 of flags deletes the object */
    /* vtable slot 0 (thiscall, one argument: the flags; ret 4): ScalarDeleting */
    void CallScalarDeleting(uint32_t flags) { ((void (CC_THISCALL *)(void *, uint32_t))VFUNC(this, 0))(this, flags); }
    void DestructBody();                           /* 0x57d510: the vtable, all nodes released, the head deleted */
    void Clear(); /* 0x57d720: remove and release all */
    /* 0x57d5e0 (thiscall, one stack argument: out; ret 4; returns out): out gets the first event of the list, whose node is
       released; the count goes down. An empty list is not checked for. */
    engine::CEvn_Logic *PopFront(engine::CEvn_Logic *out);
    /* 0x57d790 (thiscall, no argument; plain ret; returns al): true when the count equals the state (the expected count). False at
       once when the state is -1; the trace 0x4F69B0 runs when the count is above the state. Called by CMessageStacks::CheckTick. */
    bool CountMatchesState();
    /* 0x57d7e0 (thiscall, one stack argument: the byte to find; ret 4; returns al): true when a node of the list has that byte at
       +0x1C (the event's handled byte, the event being the payload at node +8). Name is a guess. */
    bool HasHandled(uint8_t handled);
    /* 0x57d770 (thiscall, one stack argument: the state; ret 4; returns eax = timeGetTime()): the state (+0x10) gets the
       argument and the stamp (+0x18) the time. The name is a guess. */
    uint32_t SetState(int32_t value);
};
static_assert(offsetof(CMessageStack, vtable) == 0x00, "CMessageStack::vtable");
static_assert(offsetof(CMessageStack, head) == 0x08, "CMessageStack::head");
static_assert(offsetof(CMessageStack, count) == 0x0C, "CMessageStack::count");
static_assert(offsetof(CMessageStack, state) == 0x10, "CMessageStack::state");
static_assert(offsetof(CMessageStack, flag) == 0x14, "CMessageStack::flag");
static_assert(offsetof(CMessageStack, stamp18) == 0x18, "CMessageStack::stamp18");
}

void CC_THISCALL S4R_CMessageStack_Clear(game::net::CMessageStack *self);
game::net::CMessageStack *CC_THISCALL S4R_CMessageStack_Construct(game::net::CMessageStack *self); /* 0x57d4b0 (ret 0) */
uint32_t CC_THISCALL S4R_CMessageStack_Append(game::net::CMessageStack *self, engine::CEvn_Logic *ev); /* 0x57d580 (ret 4) */
game::net::CMessageStack *CC_THISCALL S4R_CMessageStack_ScalarDeleting(game::net::CMessageStack *self, uint32_t flags); /* 0x57d4f0 */
void CC_THISCALL S4R_CMessageStack_DestructBody(game::net::CMessageStack *self);                                        /* 0x57d510 */
bool CC_THISCALL S4R_CMessageStack_CountMatchesState(game::net::CMessageStack *self);                                    /* 0x57d790 (ret 0) */
engine::CEvn_Logic *CC_THISCALL S4R_CMessageStack_PopFront(game::net::CMessageStack *self, engine::CEvn_Logic *out);    /* 0x57d5e0 (ret 4) */
bool CC_THISCALL S4R_CMessageStack_HasHandled(game::net::CMessageStack *self, uint32_t handled);                       /* 0x57d7e0 (ret 4) */
uint32_t CC_THISCALL S4R_CMessageStack_SetState(game::net::CMessageStack *self, int32_t value); /* 0x57d770 (ret 4) */

#endif
