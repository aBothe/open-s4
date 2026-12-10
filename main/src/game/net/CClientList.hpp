/* game/net/CClientList.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CCLIENTLIST_HPP
#define S4R_CCLIENTLIST_HPP

#include "msvc6.h"
#include "game/net/CClient.hpp"

/* CClientList.cpp */

/* the clients of the session (RTTI CClientList, vtable 0x603C74): a std::vector<CClient> in +8 / +0xC */
namespace game::net {
struct CClientList {
    char     pad0[8];
    CClient *first, *last;
    bool     Remove(unsigned addr); /* 0x5732f0 (ret 4): false when the client is not in the list */
};
}

bool CC_THISCALL S4R_CClientList_Remove(game::net::CClientList *self, unsigned addr);

#endif
