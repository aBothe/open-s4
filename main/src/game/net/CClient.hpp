/* game/net/CClient.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CCLIENT_HPP
#define S4R_CCLIENT_HPP

#include "msvc6.h"

/* CClient.cpp */

/* a connected client of the session (RTTI CClient, vtable 0x603B98; 0x20 bytes) */
namespace game::net {
struct CClient {
    void   **vtable;  /* +0x00: slot 0 the destructor */
    uint8_t  b04;     /* +0x04 */
    char     pad5[3];
    unsigned address; /* +0x08: the network address */
    unsigned f0c, f10, f14, f18, f1c;

    bool MatchesAddress(unsigned addr) { return address == addr; } /* 0x572d80 (ret 4) */

    /* 0x572D70 (thiscall, no arguments; ret 0): stores the vtable 0x603B98 only */
    void SetVtableOnly();

    /* 0x572CC0 (thiscall, one argument: the flags; ret 4; returns this): slot 0 of the vtable 0x603B98, the scalar deleting
       destructor: SetVtableOnly (0x572D70), then game_delete when bit 0 of the flags is set */
    CClient *ScalarDeleting(uint8_t flags);
};
}

bool CC_THISCALL S4R_CClient_MatchesAddress(game::net::CClient *self, unsigned addr);
void CC_THISCALL S4R_CClient_SetVtableOnly(game::net::CClient *self);
game::net::CClient *CC_THISCALL S4R_CClient_ScalarDeleting(game::net::CClient *self, uint8_t flags); /* 0x572CC0 */

#endif
