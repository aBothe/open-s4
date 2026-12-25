/* game/net/SimpleNetPopFront.hpp - a pop from a singly linked list of nodes (0x580650; the owner is a guess, CSimpleNet) */
#ifndef S4R_GAME_NET_SIMPLENETPOPFRONT_HPP
#define S4R_GAME_NET_SIMPLENETPOPFRONT_HPP

#include "msvc6.h"

namespace game::net {

/* 0x580650 (thiscall: ecx = the head slot; two stack arguments, the second is not read; ret 8; returns eax = out, and the
   caller at 0x57F39B reads the popped node through it). The first node goes to *out, and the head slot takes the node's
   first dword (its next). An empty list is not checked for, as in the original. The name is a guess. */
void **SimpleNetPopFront(void **head, void **out, uint32_t unused);

}

void **CC_THISCALL S4R_SimpleNetPopFront(void **head, void **out, uint32_t unused); /* 0x580650 (thiscall, ret 8) */

#endif
