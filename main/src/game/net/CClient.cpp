/**
 * @file CClient.cpp
 * @brief -
 * @details
 *   CClient (CClient.hpp)
 */

/* CClient.cpp - CClient (CClient.hpp) */
#include "msvc6.h"
#include "msvc6_heap.h"
#include "game/net/CClient.hpp"
#include "Win32Imports.h"
using game::net::CClient;

static_assert(sizeof(CClient) == 0x20, "CClient");

bool CC_THISCALL S4R_CClient_MatchesAddress(CClient *self, unsigned addr) { return self->MatchesAddress(addr); }

void CC_THISCALL S4R_CClient_SetVtableOnly(CClient *self)
{
    ::new (self) CClient(CClient::KeepFields{});
    S4R_NO_TAIL_JUMP();
}

CClient *CC_THISCALL S4R_CClient_ScalarDeleting(CClient *self, uint8_t flags)
{
    self->CClient::~CClient();
    if (flags & 1)
        game_delete(self);
    S4R_NO_TAIL_JUMP();
    return self;
}

/* 0x572CE0 (thiscall, one argument: the source client; ret 4; returns this): the copy constructor */
CClient *CClient::CopyConstruct(const CClient *src)
{
    ::new (this) CClient(KeepFields{});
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
    ::new (this) CClient(KeepFields{});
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
