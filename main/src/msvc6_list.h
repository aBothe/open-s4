/* msvc6_list.h - std::list<T> as VC6 lays it out (for objects of the original that hold one)
 *
 * VC6 layout (0x0C bytes): the allocator object (1 byte, padded to 4), then _Head (the sentinel node) and _Size.
 * A node is { _Next, _Prev, value } with the value at +8. The sentinel is allocated from the game's heap, like the
 * original's operator new; its value is not used. Only the layout is shared with the original: the rebuilt code
 * builds and walks the list in the same way.
 */
#ifndef S4R_MSVC6_LIST_H
#define S4R_MSVC6_LIST_H

#include "msvc6.h"
#include "util/GameHeap.hpp"

namespace msvc6 {

template <class T> struct ListNode {
    ListNode *next;  /* +0x00: _Next */
    ListNode *prev;  /* +0x04: _Prev */
    T         value; /* +0x08 */
};

template <class T> struct List {
    uint8_t    alloc;  /* +0x00: the allocator object (padded to 4 bytes), not read by the rebuilt code */
    uint8_t    pad1[3];
    ListNode<T> *head; /* +0x04: _Head, the sentinel node: head->next is the first element, head->prev the last */
    unsigned   size;   /* +0x08: _Size */

    /* the constructor of an empty list: a sentinel that points to itself, size 0 */
    void InitEmpty()
    {
        head = util::Alloc<ListNode<T>>();
        head->next = head;
        head->prev = head;
        size = 0;
    }

    /* the destructor: every node is unlinked and freed, then the sentinel */
    void Destroy()
    {
        ListNode<T> *const sentinel = head;
        for (ListNode<T> *node = sentinel->next; node != sentinel;) {
            ListNode<T> *const next = node->next;
            node->prev->next = next;
            next->prev = node->prev;
            game_delete(node);
            --size;
            node = next;
        }
        game_delete(head);
        head = nullptr;
        size = 0;
    }
};

static_assert(sizeof(List<uint32_t>) == 0x0C, "msvc6::List is 0x0C bytes");
static_assert(offsetof(List<uint32_t>, head) == 0x04, "List::head");
static_assert(offsetof(List<uint32_t>, size) == 0x08, "List::size");
static_assert(offsetof(ListNode<uint32_t>, value) == 0x08, "ListNode::value");

}

#endif
