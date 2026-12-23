/* game/net/CMessageStack.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CMESSAGESTACK_HPP
#define S4R_CMESSAGESTACK_HPP

#include "msvc6.h"
#include "game/net/SMsgNode.hpp"

/* CMessageStack.cpp */

/* A stack of messages of one player (the name is a guess): a std::list in +8 / +0xC */
#define VTBL_CMessageStack ((const void *)0x00604214)

namespace game::net {
struct CMessageStack {
    const void *vtable; /* +0x00: VTBL_CMessageStack (RTTI CMsgStack) */
    char      pad04[4];
    SMsgNode  *head;  /* +0x08: the list's head node */
    int        count; /* +0x0C */
    int        state; /* +0x10 */
    uint8_t    flag;  /* +0x14: set for a player taken over by the computer */
    uint32_t   stamp18; /* +0x18: timeGetTime() + delay, set by CMessageStacks::SetTimers (the object is 0x1C bytes) */

    CMessageStack *ScalarDeleting(uint32_t flags); /* 0x57d4f0 (ret 4): slot 0; bit 0 of flags deletes the object */
    void DestructBody();                           /* 0x57d510: the vtable, all nodes released, the head deleted */
    void Clear(); /* 0x57d720: remove and release all */
};
static_assert(offsetof(CMessageStack, vtable) == 0x00, "CMessageStack::vtable");
static_assert(offsetof(CMessageStack, head) == 0x08, "CMessageStack::head");
static_assert(offsetof(CMessageStack, count) == 0x0C, "CMessageStack::count");
static_assert(offsetof(CMessageStack, state) == 0x10, "CMessageStack::state");
static_assert(offsetof(CMessageStack, flag) == 0x14, "CMessageStack::flag");
static_assert(offsetof(CMessageStack, stamp18) == 0x18, "CMessageStack::stamp18");
}

void CC_THISCALL S4R_CMessageStack_Clear(game::net::CMessageStack *self);
game::net::CMessageStack *CC_THISCALL S4R_CMessageStack_ScalarDeleting(game::net::CMessageStack *self, uint32_t flags); /* 0x57d4f0 */
void CC_THISCALL S4R_CMessageStack_DestructBody(game::net::CMessageStack *self);                                        /* 0x57d510 */

#endif
