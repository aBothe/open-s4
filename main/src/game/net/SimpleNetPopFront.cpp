/* game/net/SimpleNetPopFront.cpp - 0x580650, a pop from a singly linked list (see SimpleNetPopFront.hpp) */
#include "msvc6.h"
#include "game/net/SimpleNetPopFront.hpp"

namespace game::net {

/* 0x580650: mov edx,[ecx]; mov eax,[edx]; mov [ecx],eax; mov eax,[esp+4]; mov [eax],edx; ret 8
   The first node is taken from the head slot, the head takes that node's next, and the node goes to *out. */
void **SimpleNetPopFront(void **head, void **out, uint32_t unused)
{
    (void)unused;
    void *node = *head;
    *head      = *static_cast<void **>(node);
    *out       = node;
    return out;
}

}

/* 0x580650 (thiscall, ret 8): the hook. The return value is in eax, as the original leaves it. */
void **CC_THISCALL S4R_SimpleNetPopFront(void **head, void **out, uint32_t unused)
{
    void **result = game::net::SimpleNetPopFront(head, out, unused);
    S4R_NO_TAIL_JUMP();
    return result;
}
