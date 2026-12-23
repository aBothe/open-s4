/**
 * @file CClientList.cpp
 * @brief CClientList
 * @details
 *   CClientList (CClientList.hpp)
 */

/* CClientList.cpp - CClientList (CClientList.hpp) */
#include "s4.h"
#include "game/net/CClientList.hpp"
using game::net::CClientList;
using game::net::CClient;

/* 0x5732F0 (ret 4): remove the client with this address: the following ones move down (all but the vtable
   and the padding after +4), the last one is destroyed (virtual destructor without delete) */
bool CClientList::Remove(unsigned addr)
{
    if (!first)
        return false;
    unsigned n = (unsigned)(last - first);
    unsigned i = 0;
    for (; i < n; i++)
        if (first[i].MatchesAddress(addr))
            break;
    if (i >= n)
        return false;
    for (CClient *c = &first[i]; c + 1 != last; c++) {
        c->b04     = c[1].b04;
        c->address = c[1].address;
        c->f0c     = c[1].f0c;
        c->f10     = c[1].f10;
        c->f14     = c[1].f14;
        c->f18     = c[1].f18;
        c->f1c     = c[1].f1c;
    }
    CClient *dead = last - 1;
    ((void (CC_THISCALL *)(void *, int))dead->vtable[0])(dead, 0);
    last--;
    return true;
}

bool CC_THISCALL S4R_CClientList_Remove(CClientList *self, unsigned addr) { return self->Remove(addr); }

/* 0x572E60 (thiscall, no arguments; ret 0): the destructor body. It stores the vtable 0x603C74, runs the slot 0 of each
   client from the first up to the end pointer with flag 0 (the client's destructor, which does not free it), frees the
   array (game_delete, 0x5AFEF6) and clears the three pointers. */
static_assert(sizeof(CClient) == 0x20, "CClient is 0x20 bytes: the destructor loop steps by 0x20 as the original");

void CClientList::DestructBody()
{
    vtable = reinterpret_cast<void **>(static_cast<uintptr_t>(0x00603C74u));
    for (CClient *c = first; c != last; c++)
        ((void (CC_THISCALL *)(void *, int))c->vtable[0])(c, 0);
    game_delete(first);
    first = nullptr;
    last = nullptr;
    capacityEnd = nullptr;
}

/* 0x572E40 (thiscall, one argument: the flags; ret 4; returns this): the scalar deleting destructor of the vtable slot 0 */
CClientList *CClientList::ScalarDeleting(uint8_t flags)
{
    DestructBody();
    if ((flags & 1) != 0)
        game_delete(this);
    return this;
}

void CC_THISCALL S4R_CClientList_DestructBody(CClientList *self)
{
    self->DestructBody();
    S4R_NO_TAIL_JUMP();
}

CClientList *CC_THISCALL S4R_CClientList_ScalarDeleting(CClientList *self, uint8_t flags)
{
    CClientList *result = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x5732B0 (thiscall, no arguments; ret 0; returns al): true when the flag byte at +4 of every client is set. The list starts
   at first; an empty list (a null first) gives true, as the original does. The name is a guess. */
bool CClientList::AllFlagged() const
{
    if (!first)
        return true;
    for (const CClient *c = first; c != last; c++)
        if (c->b04 == 0)
            return false;
    return true;
}

bool CC_THISCALL S4R_CClientList_AllFlagged(const CClientList *self)
{
    bool result = self->AllFlagged();
    S4R_NO_TAIL_JUMP();
    return result;
}
