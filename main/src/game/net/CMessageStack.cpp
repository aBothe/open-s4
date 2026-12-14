/**
 * @file CMessageStack.cpp
 * @brief CMessageStack, CMessageStacks
 * @details
 *   `src/game/net/CMessageStack.cpp`, `src/game/net/CMessageStacks.cpp`
 *   the scalar deleting destructors and destructor bodies: 0x57D4F0 and 0x57D510; 0x57DD60 and 0x57DD80. Read in full.
 *
 *   CMessageStack (CMessageStack.hpp)
 */

/* CMessageStack.cpp - CMessageStack (CMessageStack.hpp) */
#include "s4.h"
#include "game/net/CMessageStack.hpp"
#include "game/net/SMsgNode.hpp"
using game::net::CMessageStack;
using game::net::SMsgNode;

/* 0x57D720: take every node out of the list, release its object (slot 2) and delete the node */
void CMessageStack::Clear()
{
    if (count == 0)
        return;
    do {
        SMsgNode *node = head->next;
        node->prev->next = node->next;
        node->next->prev = node->prev;
        ((void (CC_THISCALL *)(void *, int))node->object[2])(&node->object, 0);
        operator delete(node);
        count--;
    } while (count != 0);
}

/* 0x57D510 (thiscall, ret 0): the destructor body. The vtable is stored first; then the nodes are taken out one after
   another (the next one is read before the unlink), each payload is destroyed with its slot 2 (flag 0) and the node is
   deleted; the count goes down with each node; the head (the sentinel) is deleted last and the head and count are
   zeroed. The original's test for a null object is not kept: the vtable store before it would fault on null. */
void CMessageStack::DestructBody()
{
    vtable = VTBL_CMessageStack;
    SMsgNode *sentinel = head;
    SMsgNode *node     = sentinel->next;
    while (node != sentinel) {
        SMsgNode *next = node->next;
        node->prev->next = node->next;
        node->next->prev = node->prev;
        ((void (CC_THISCALL *)(void *, int))node->object[2])(&node->object, 0);
        game_delete(node);
        count--;
        node = next;
    }
    game_delete(sentinel);
    head  = NULL;
    count = 0;
}

/* 0x57D4F0 (thiscall, ret 4): the scalar deleting destructor; bit 0 of the flags deletes the object; returns this */
CMessageStack *CMessageStack::ScalarDeleting(uint32_t flags)
{
    DestructBody();
    if (flags & 1)
        game_delete(this);
    return this;
}

void CC_THISCALL S4R_CMessageStack_Clear(CMessageStack *self) { self->Clear(); }
CMessageStack *CC_THISCALL S4R_CMessageStack_ScalarDeleting(CMessageStack *self, uint32_t flags) { return self->ScalarDeleting(flags); }
void CC_THISCALL S4R_CMessageStack_DestructBody(CMessageStack *self) { self->DestructBody(); }
