/* game/net/CClient.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CCLIENT_HPP
#define S4R_CCLIENT_HPP

#include "msvc6.h"

/* CClient.cpp */

/* a connected client of the session (RTTI CClient, vtable 0x603B98; 0x20 bytes) */
namespace game::net {
struct CClient {
    /* for construction in place: only the vtable is set */
    struct KeepFields {};
    explicit CClient(KeepFields) {}
    virtual ~CClient() {} /* slot 0; the original's stores the vtable only */

    uint8_t  b04;     /* +0x04 */
    char     pad5[3];
    unsigned address; /* +0x08: the network address */
    unsigned f0c, f10, f14, f18, f1c;

    bool MatchesAddress(unsigned addr) { return address == addr; } /* 0x572d80 (ret 4) */

    /* 0x572CE0 (thiscall, one argument: the source client; ret 4; returns this): the copy constructor. The vtable 0x603B98,
       the address, f10, f14, f1c and b04 are copied, f0c is zeroed (f18 is not copied). */
    CClient *CopyConstruct(const CClient *src);

    /* 0x572D20 (thiscall, two stack arguments: the address and arg2; ret 8; returns this): the constructor. f14 is cleared,
       then the vtable 0x603B98 is stored, the address is set, f10 and f14 take timeGetTime (a guess: time stamps), f1c = arg2,
       f0c = 0 and b04 = 0. */
    CClient *Construct(unsigned addr, unsigned arg2);

    /* 0x572C90 (thiscall, no arguments; ret 0; returns this): the default constructor part: b04, f0c, f10, f14, f18 = 0, f1c = -1,
       then the vtable 0x603B98. The address field is not written. */
    CClient *ConstructEmpty();
};
}

bool CC_THISCALL S4R_CClient_MatchesAddress(game::net::CClient *self, unsigned addr);
void CC_THISCALL S4R_CClient_SetVtableOnly(game::net::CClient *self);
game::net::CClient *CC_THISCALL S4R_CClient_ScalarDeleting(game::net::CClient *self, uint8_t flags); /* 0x572CC0 */
game::net::CClient *CC_THISCALL S4R_CClient_CopyConstruct(game::net::CClient *self, const game::net::CClient *src); /* 0x572CE0 */
game::net::CClient *CC_THISCALL S4R_CClient_Construct(game::net::CClient *self, unsigned addr, unsigned arg2); /* 0x572D20 */
game::net::CClient *CC_THISCALL S4R_CClient_ConstructEmpty(game::net::CClient *self); /* 0x572C90 */

#endif
