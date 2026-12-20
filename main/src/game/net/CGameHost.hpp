/* game/net/CGameHost.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CGAMEHOST_HPP
#define S4R_CGAMEHOST_HPP

#include "msvc6.h"
#include "engine/IEventEngine.hpp"
#include "game/net/CClientList.hpp"
#include "game/net/CMessageStacks.hpp"

/* CGameHost.cpp */

/* The session object (RTTI CGameHost, vtable 0x603F64; at *(g_pNetGame + 8)) */
namespace game::net {
class CGameHost {
public:
    char            pad0[8];
    uint8_t         isHost;        /* +0x08: this machine is the host */
    uint8_t         b09;           /* +0x09 */
    uint8_t         deliverAsync;  /* +0x0A: send asynchronous messages to the other players */
    char            padB[5];
    CClientList    *clients;       /* +0x10 */
    CMessageStacks *stacks;        /* +0x14 */
    char            pad18[0xC4 - 0x18];
    void           *engine;        /* +0xC4: the network engine (INetworkEngine) */
    char            padC8[0x108 - 0xC8];
    uint8_t         refusesStart;  /* +0x108: NetGame::Start returns false while set (the name is a guess) */

    bool  DropPlayer(unsigned addr);                       /* 0x579ab0 (ret 4): a player left the session */
    void  SendAsyncMessage(engine::CEvn_Logic *ev, uint8_t mask);  /* 0x57a0e0 (ret 8): to the players of the mask */
    int   Tick2();                                         /* 0x57a2d0 */
    int   Tick();                                          /* 0x57a2e0 */
    bool  IsLocalAddress(unsigned addr);                   /* 0x57b360 (ret 4) */
    bool  SendGameResult(int value);                       /* 0x57bc80 (ret 4): to the game database (BBGC) */
    /* 0x4D3160 (cdecl, no arguments; ret 0; eax result): the AI level, the global at 0x7B8DF8. The map generation reads it through
       this getter (the meaning of the value: the level that the game setup uses, see CGameHost.cpp). */
    static int CC_CDECL AILevel();
    msvc6::MsvcString *AddressText(msvc6::MsvcString *out, unsigned addr); /* 0x5746c0 (ret 8) */
};
}

int  CC_CDECL S4R_CGameHost_AILevel(); /* 0x4D3160 */
bool CC_THISCALL S4R_CGameHost_DropPlayer(game::net::CGameHost *self, unsigned addr);
void CC_THISCALL S4R_CGameHost_SendAsyncMessage(game::net::CGameHost *self, engine::CEvn_Logic *ev, uint8_t mask);
int  CC_THISCALL S4R_CGameHost_Tick2(game::net::CGameHost *self);
int  CC_THISCALL S4R_CGameHost_Tick(game::net::CGameHost *self);
bool CC_THISCALL S4R_CGameHost_IsLocalAddress(game::net::CGameHost *self, unsigned addr);
bool CC_THISCALL S4R_CGameHost_SendGameResult(game::net::CGameHost *self, int value);
msvc6::MsvcString *CC_THISCALL S4R_CGameHost_AddressText(game::net::CGameHost *self, msvc6::MsvcString *out, unsigned addr);
bool CC_THISCALL S4R_CGameHost_SetStacksOnce(game::net::CGameHost *self, game::net::CMessageStacks *stacks); /* 0x579620 (ret 4) */

#endif
