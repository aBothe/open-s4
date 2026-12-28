/**
 * @file CClient.cpp
 * @brief -
 * @details
 *   CClient (CClient.hpp)
 */

/* CClient.cpp - CClient (CClient.hpp) */
#include "s4.h"
#include "StoreVtable.hpp"
#include "game/net/CClient.hpp"
#include "Win32Imports.h"
using game::net::CClient;

static_assert(sizeof(CClient) == 0x20, "CClient");

bool CC_THISCALL S4R_CClient_MatchesAddress(CClient *self, unsigned addr) { return self->MatchesAddress(addr); }

/* 0x572D70 (thiscall, no arguments; ret 0): stores the vtable 0x603B98 only */
void CClient::SetVtableOnly()
{
    StoreVtable(this, reinterpret_cast<const void *>(kVtable));
}

void CC_THISCALL S4R_CClient_SetVtableOnly(CClient *self)
{
    self->SetVtableOnly();
    S4R_NO_TAIL_JUMP();
}

/* 0x572CC0 (thiscall, one argument: the flags; ret 4; returns this): slot 0 of the vtable 0x603B98, the scalar deleting
   destructor: SetVtableOnly (0x572D70), then game_delete when bit 0 of the flags is set */
CClient *CClient::ScalarDeleting(uint8_t flags)
{
    SetVtableOnly();
    if ((flags & 1) != 0)
        game_delete(this);
    return this;
}

CClient *CC_THISCALL S4R_CClient_ScalarDeleting(CClient *self, uint8_t flags)
{
    CClient *result = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x572CE0 (thiscall, one argument: the source client; ret 4; returns this): the copy constructor */
CClient *CClient::CopyConstruct(const CClient *src)
{
    StoreVtable(this, reinterpret_cast<const void *>(kVtable));
    address = src->address;
    f10     = src->f10;
    f14     = src->f14;
    f1c     = src->f1c;
    f0c     = 0;
    b04     = src->b04;
    return this;
}

CClient *CC_THISCALL S4R_CClient_CopyConstruct(CClient *self, const CClient *src)
{
    CClient *result = self->CopyConstruct(src);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x572D20 (thiscall, two stack arguments: the address and arg2; ret 8; returns this): the constructor. timeGetTime is
   read through the import slot 0x5C194C, as CGameHost_Session.cpp does. */
CClient *CClient::Construct(unsigned addr, unsigned arg2)
{
    f14 = 0;
    StoreVtable(this, reinterpret_cast<const void *>(kVtable));
    address = addr;
    f10     = winapi::winmm::timeGetTime();
    f14     = winapi::winmm::timeGetTime();
    f1c     = arg2;
    f0c     = 0;
    b04     = 0;
    return this;
}

CClient *CC_THISCALL S4R_CClient_Construct(CClient *self, unsigned addr, unsigned arg2)
{
    CClient *result = self->Construct(addr, arg2);
    S4R_NO_TAIL_JUMP();
    return result;
}
