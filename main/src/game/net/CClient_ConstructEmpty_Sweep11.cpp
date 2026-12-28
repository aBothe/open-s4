/* game/net/CClient_ConstructEmpty_Sweep11.cpp - CClient::ConstructEmpty (0x572C90), the default constructor part of CClient
   (see CClient.hpp). The address field (+0x08) is not written by the original. */
#include "msvc6.h"
#include "game/net/CClient.hpp"
#include "StoreVtable.hpp"

namespace game::net {

/* 0x572C90 (thiscall, no arguments; ret 0; returns this in eax): b04 = 0, f0c, f10, f14, f18 = 0, f1c = -1, then the vtable 0x603B98 */
CClient *CClient::ConstructEmpty()
{
    b04 = 0;
    f0c = 0;
    f10 = 0;
    f14 = 0;
    f18 = 0;
    f1c = 0xFFFFFFFFu;
    StoreVtable(this, reinterpret_cast<const void *>(kVtable));
    return this;
}

}

/* 0x572C90 (thiscall, no arguments; ret 0; returns this) */
game::net::CClient *CC_THISCALL S4R_CClient_ConstructEmpty(game::net::CClient *self)
{
    game::net::CClient *result = self->ConstructEmpty();
    S4R_NO_TAIL_JUMP();
    return result;
}
