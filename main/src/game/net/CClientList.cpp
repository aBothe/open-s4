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
