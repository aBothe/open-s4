/* CMessageStack.cpp - CMessageStack (CMessageStack.hpp) */
#include "s4.h"
#include "game/net/CMessageStack.hpp"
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

void CC_THISCALL S4R_CMessageStack_Clear(CMessageStack *self) { self->Clear(); }
