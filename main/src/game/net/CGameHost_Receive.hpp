/* game/net/CGameHost_Receive.hpp - the receive step of CGameHost::Poll (0x575100) */
#pragma once

#include "msvc6.h"

namespace game::net {
class CGameHost;
}

/* 0x575100 (thiscall, no arguments; plain ret): pops the network engine's messages and handles each one by its kind */
void CC_THISCALL S4R_CGameHost_ReceiveMessages(game::net::CGameHost *self);
