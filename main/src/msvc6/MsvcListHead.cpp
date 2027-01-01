/**
 * @file MsvcListHead.cpp
 * @brief msvc6::MsvcListHead (guess: the VC6 std::list header; the erase of one node)
 * @details
 *   `src/msvc6/MsvcListHead.cpp` (with `MsvcListHead.hpp`)
 *   the list erase 0x420500 (thiscall, two stack arguments, ret 8); hooked. The callers in the exe are 0x41EEA8,
 *   0x46929F (the vehicle base destructor), 0x46E9D9, 0x46F8C7 and 0x47A3A8; the rebuilt CBuilding and CVehicle code calls
 *   the original by address and reaches the hook.
 */

/*
 * MSVC6 std::list erase of one node, original 0x420500 (thiscall, ret 8).
 *
 * Original code (the first stack argument is the out pointer, the second the node):
 *   next = node->next; prev = node->prev;
 *   prev->next = next;
 *   next->prev = prev;
 *   game_delete(node);
 *   size = size - 1;   (the size is the dword at +0x08 of the list object)
 *   *out = next;
 */
#include "msvc6/MsvcListHead.hpp"
#include "msvc6.h"
#include "msvc6_heap.h"

namespace msvc6 {

/*
 * MSVC6 std::list header init, original 0x4204B0 (thiscall, one stack argument, ret 4).
 *
 * Original code:
 *   allocByte = *allocRef;
 *   head = operator new(0xC);  head->prev = head;  head->next = head;
 *   sentinel = head;  size = 0;
 *   return this;
 */
MsvcListHead *MsvcListHead::Init(const uint8_t *allocRef)
{
    allocByte = *allocRef;
    MsvcListNode *node = static_cast<MsvcListNode *>(game_new(0x0C));
    node->prev = node;
    node->next = node;
    head = node;
    size = 0;
    return this;
}

MsvcListHead *CC_THISCALL S4R_MsvcListHead_Init(MsvcListHead *self, const uint8_t *allocRef)
{
    MsvcListHead *r = self->Init(allocRef);
    S4R_NO_TAIL_JUMP();
    return r;
}

void MsvcListHead::Erase(MsvcListNode **out, MsvcListNode *node)
{
    MsvcListNode *next = node->next;
    MsvcListNode *prev = node->prev;
    prev->next = next;
    next->prev = prev;
    game_delete(node);
    size = size - 1;
    *out = next;
}

void CC_THISCALL S4R_MsvcListHead_Erase(MsvcListHead *self, MsvcListNode **out, MsvcListNode *node)
{
    self->Erase(out, node);
    S4R_NO_TAIL_JUMP();
}

} /* namespace msvc6 */
