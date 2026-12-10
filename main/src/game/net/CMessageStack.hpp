/* game/net/CMessageStack.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CMESSAGESTACK_HPP
#define S4R_CMESSAGESTACK_HPP

#include "msvc6.h"

/* CMessageStack.cpp */

/* an element of the list of a message stack: next, prev and an object with a virtual destructor-like
   function (slot 2) */
namespace game::net {
struct SMsgNode {
    SMsgNode *next, *prev;
    void    **object;
};
}

/* A stack of messages of one player (the name is a guess): a std::list in +8 / +0xC */
namespace game::net {
struct CMessageStack {
    char      pad0[8];
    SMsgNode  *head;  /* +0x08: the list's head node */
    int        count; /* +0x0C */
    int        state; /* +0x10 */
    uint8_t    flag;  /* +0x14: set for a player taken over by the computer */

    void Clear(); /* 0x57d720: remove and release all */
};
}

void CC_THISCALL S4R_CMessageStack_Clear(game::net::CMessageStack *self);

#endif
