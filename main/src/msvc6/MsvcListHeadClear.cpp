/**
 * @file MsvcListHeadClear.cpp
 * @brief msvc6::MsvcListHead::Clear, the list clear 0x501690 (MsvcListHead.hpp). Owner: the object at this + 0x2040 of a class
 *        that is not identified; the layout is the VC6 std::list layout.
 */

#include "msvc6.h"
#include "msvc6_heap.h"
#include "msvc6/MsvcListHead.hpp"

namespace msvc6 {

/*
 * 0x501690 (thiscall, no argument; ret 0; eax = 0 on exit). Original:
 *   ebx = head (sentinel); esi = head->next
 *   while (esi != ebx):
 *       node = esi; esi = node->next
 *       node->prev->next = node->next; node->next->prev = node->prev   (the unlink)
 *       game_delete(node); size = size - 1
 *   game_delete(head); head = 0; size = 0; eax = 0
 */
void MsvcListHead::Clear()
{
    MsvcListNode *sentinel = head;
    MsvcListNode *node = sentinel->next;
    while (node != sentinel) {
        MsvcListNode *following = node->next;
        MsvcListNode *previous = node->prev;
        previous->next = following;
        following->prev = previous;
        game_delete(node);
        size = size - 1;
        node = following;
    }
    game_delete(sentinel);
    head = nullptr;
    size = 0;
}

/* 0x501690 (thiscall, no argument; ret 0; returns eax = 0, as the original leaves it) */
int32_t CC_THISCALL S4R_MsvcListHead_Clear(MsvcListHead *self)
{
    self->Clear();
    S4R_NO_TAIL_JUMP();
    return 0;
}

} /* namespace msvc6 */
