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
