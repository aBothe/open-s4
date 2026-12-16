/*
 * MSVC6 std::list header (the object that owns the sentinel and the size), as the originals 0x4204B0 and 0x420500 use it.
 *
 * Layout (the original code, thiscall on the list object):
 *   +0x00: the allocator byte, copied from the argument of Init
 *   +0x04: the sentinel (head) node, a self-linked node of 0xC bytes made by Init
 *   +0x08: the size (a dword; Init sets it to 0, the erase decrements it)
 */
#ifndef S4R_MSVC6_MSVCLISTHEAD_HPP
#define S4R_MSVC6_MSVCLISTHEAD_HPP

#include "msvc6.h"
#include "msvc6/MsvcListNode.hpp"

namespace msvc6 {

struct MsvcListHead {
    uint8_t allocByte;      /* +0x00 */
    uint8_t pad01[3];
    MsvcListNode *head;     /* +0x04: the sentinel node */
    uint32_t size;          /* +0x08 */

    /* 0x4204B0 (thiscall, one stack argument: a reference to the allocator byte; ret 4): the allocator byte is copied,
     * a self-linked sentinel of 0xC bytes is made, and the size is 0. Returns this. */
    MsvcListHead *Init(const uint8_t *allocRef);

    /* 0x420500 (thiscall, two stack arguments: the out pointer, then the node; ret 8): unlinks the node from its
     * neighbours, frees it, decrements the size and writes the node's old next link to the out pointer. */
    void Erase(MsvcListNode **out, MsvcListNode *node);
};

static_assert(offsetof(MsvcListHead, allocByte) == 0x00, "allocByte");
static_assert(offsetof(MsvcListHead, head) == 0x04, "head");
static_assert(offsetof(MsvcListHead, size) == 0x08, "size");
static_assert(sizeof(MsvcListHead) == 0x0C, "size of the list head fields");

/* the hooks of 0x4204B0 and 0x420500: each thunk calls the member on the list object */
MsvcListHead *CC_THISCALL S4R_MsvcListHead_Init(MsvcListHead *self, const uint8_t *allocRef);
void CC_THISCALL S4R_MsvcListHead_Erase(MsvcListHead *self, MsvcListNode **out, MsvcListNode *node);

} /* namespace msvc6 */

#endif
