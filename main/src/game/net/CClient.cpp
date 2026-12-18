/**
 * @file CClient.cpp
 * @brief -
 * @details
 *   CClient (CClient.hpp)
 */

/* CClient.cpp - CClient (CClient.hpp) */
#include "s4.h"
#include "game/net/CClient.hpp"
using game::net::CClient;

static_assert(sizeof(CClient) == 0x20, "CClient");

bool CC_THISCALL S4R_CClient_MatchesAddress(CClient *self, unsigned addr) { return self->MatchesAddress(addr); }

/* 0x572D70 (thiscall, no arguments; ret 0): stores the vtable 0x603B98 only */
void CClient::SetVtableOnly()
{
    vtable = reinterpret_cast<void **>(static_cast<uintptr_t>(0x00603B98u));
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
