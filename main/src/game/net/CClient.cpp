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
