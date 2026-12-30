/* game/net/CNetGame.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CNETGAME_HPP
#define S4R_CNETGAME_HPP

#include "config/ConfigVariables.hpp"
#include "msvc6.h"
#include "msvc6_string.h"
#include "engine/IEventEngine.hpp"
#include "game/net/CGameHost.hpp"

/* CNetGame.cpp */

namespace game::net {
/* The object at g_pNetGame (the name is a guess): the session's front, its host at +8. Its vtable had the RTTI name
 * INetworkEngine; the only slot is the scalar deleting destructor (slot 0). 0x18 bytes (game_new(0x18) in the callers). */
class CNetGame {
public:
    /* 0x57C6B0 (thiscall, one stack argument: the flag; ret 4): the constructor. The fields are as in the original (the host
     * is made later by Start). Its thunk returns this. */
    CNetGame(bool flag);
    /* 0x57C710 body: the host (+8) is released through its slot 0 with flag 1, and the pointer is cleared */
    ~CNetGame();
    static CNetGame * &Current() { static CNetGame *value{}; return value; } /* 0xA32A38: the pointer at 0xA32A38 (g_pNetGame) */
    /* the two dwords the constructor copies into setup10 and setup14 (their meaning is not known) */
    static uint32_t &SetupA() { return reinterpret_cast<uint32_t &>(::config::ConfigVariables::Value(::config::ConfigVariable::NETWORK_SenderPort)); }
    static uint32_t &SetupB() { return reinterpret_cast<uint32_t &>(::config::ConfigVariables::Value(::config::ConfigVariable::NETWORK_ReceiverPort)); }
    uint8_t     isHost;     /* +0x04: first argument of Start (the local creator); the game's end statistic prints it as Host or Client */
    uint8_t     pad05;      /* +0x05: zeroed by the constructor */
    uint8_t     tickReady;  /* +0x06: zeroed by the constructor; CStateGame::Run keeps the host's TickReady(true) here while the tick runs */
    CGameHost  *host;       /* +0x08: the session's host (CGameHost), made by Start */
    uint8_t     usesNetwork; /* +0x0C: argument of the constructor; clear gives the loopback address 127.0.0.1 (a guess from HostAddress) */
    uint8_t     pad0D[3];
    uint32_t    setup10;    /* +0x10: copied from the global 0xA31B80 by the constructor (its use is not known) */
    uint32_t    setup14;    /* +0x14: copied from the global 0xA31B50 by the constructor (its use is not known) */

    msvc6::MsvcString *AddressText(msvc6::MsvcString *out, unsigned addr); /* 0x4ca690 (ret 8) */
    void        SendTo(engine::CEvn_Event *ev, uint8_t mask);        /* 0x57ca90 (ret 8): to the players of the mask */
    /* 0x57C880 (thiscall, four stack arguments: the message type, wParam, lParam and the player; ret 0x10; returns eax): traces
     * the message (0x664980), then, when the player is active or the type is 0xFA2, queues a logic event on the
     * host (0x57A050). The callers ignore the result; the eax is kept as the original leaves it. */
    uint32_t    SendNetMessage(uint32_t type, uint32_t wParam, uint32_t lParam, uint32_t player);
    /* 0x57C710 (thiscall, no stack argument; plain ret): the destructor body, see the destructor */
    void        DtorBody();
    /* 0x57C6F0 (vtable slot 0; thiscall, one stack argument; ret 4): runs DtorBody, then frees the object
     * (operator delete at 0x5AFEF6) when bit 0 of flags is set. Returns this. */
    virtual void *DeletingDestructor(uint8_t flags);
    /* 0x57C980 (thiscall, one stack argument: the event, a CEvn_Logic; ret 4; returns eax): the message is traced (0x664980), then a
       player that is not active gets nothing (unless the type is 0xFA2); otherwise the event is copied into a CEvn_Logic and queued on
       the host (CGameHost::QueueEvent). The eax is (value & ~0xFF) | 1: the event pointer on the skip path, else the queue's result.
       The send-event family (CStateGame_Run, CInputProcessor, CEcoManager, CAIDarkTribe) calls it. */
    uint32_t    Send(engine::CEvn_Event *ev);
    /* 0x57CC30 (thiscall, one stack argument: the event out; ret 4; returns out): the host's next event is taken into out by
       CGameHost::NextEvent (0x57A2F0; it reads the message stacks at +0x14). */
    engine::CEvn_Logic *FetchHostEvent(engine::CEvn_Logic *out);
    /* 0x57CC60 (thiscall, no arguments; ret 0): called after a save when the session exists: when the host (+8) is set, the
       host's SetStackTimers (0x57BF60) gets the dword at 0xA31BE0 */
    void        NetSaveDone();
    /* 0x57C860 (thiscall, no arguments; plain ret; returns al): with usesNetwork and a host, the host's 0x574970 gives the result
       (the original jumps there; the callers test al only); otherwise true */
    bool        Poll();
    /* 0x57CB40 (thiscall, no arguments; ret 0): while usesNetwork and Poll() hold, Poll runs; then each event the host hands out
       (0x57CC30, the host's fetch) with a player is sent to the engine as a CEvn_Logic copy, until one has no player.
       The eax of the original is a stack address and the callers ignore it. */
    void        Pump();
    /* 0x4CCC20 (thiscall, the name as one argument by value; ret 0x10; returns eax): a copy of the name's text (up to a NUL) goes to
     * the host's ResolveNameThroughEngine (0x4CCCF0); the name is released here. The name is a guess: the result is the code that the
     * lobby connect keeps as its error code. */
    uint32_t    ResolveHostName(msvc6::MsvcString name);
};
static_assert(offsetof(CNetGame, tickReady) == 0x06, "CNetGame::tickReady");
static_assert(sizeof(CNetGame) == 0x18, "CNetGame: game_new(0x18) in the callers");
static_assert(offsetof(CNetGame, isHost) == 0x04, "CNetGame::isHost");
static_assert(offsetof(CNetGame, host) == 0x08, "CNetGame::host");
static_assert(offsetof(CNetGame, usesNetwork) == 0x0C, "CNetGame::usesNetwork");
static_assert(offsetof(CNetGame, setup10) == 0x10, "CNetGame::setup10");
static_assert(offsetof(CNetGame, setup14) == 0x14, "CNetGame::setup14");
}

msvc6::MsvcString *CC_THISCALL S4R_CNetGame_AddressText(game::net::CNetGame *self, msvc6::MsvcString *out, unsigned addr);
void CC_THISCALL S4R_CNetGame_SendTo(game::net::CNetGame *self, engine::CEvn_Event *ev, uint8_t mask);
/* 0x57C6B0: constructor (ret 4), returns this; the bool is stored at +0x0C (placement new of CNetGame) */
void *CC_THISCALL S4R_CNetGame_ctor(game::net::CNetGame *self, bool flag);
/* 0x57C6F0: the scalar deleting destructor (see CNetGame::DeletingDestructor) */
void *CC_THISCALL S4R_CNetGame_DeletingDestructor(game::net::CNetGame *self, uint8_t flags);
void CC_THISCALL S4R_CNetGame_DtorBody(game::net::CNetGame *self);       /* 0x57C710 (thiscall; plain ret) */
uint32_t CC_THISCALL S4R_CNetGame_HostAddress(game::net::CNetGame *self); /* 0x4D3170 (thiscall; plain ret): usesNetwork ? host->LocalAddress : 0x0100007F */
void CC_THISCALL S4R_CNetGame_NetSaveDone(game::net::CNetGame *self); /* 0x57CC60 (ret 0) */
bool CC_THISCALL S4R_CNetGame_Poll(game::net::CNetGame *self);       /* 0x57C860 (ret 0) */
void CC_THISCALL S4R_CNetGame_Pump(game::net::CNetGame *self);       /* 0x57CB40 (ret 0) */
uint32_t CC_THISCALL S4R_CNetGame_ResolveHostName(game::net::CNetGame *self, msvc6::MsvcString name); /* 0x4CCC20 (ret 0x10) */
uint32_t CC_THISCALL S4R_CNetGame_Send(game::net::CNetGame *self, engine::CEvn_Event *ev); /* 0x57C980 (ret 4) */
engine::CEvn_Logic *CC_THISCALL S4R_CNetGame_FetchHostEvent(game::net::CNetGame *self, engine::CEvn_Logic *out); /* 0x57CC30 (ret 4) */
uint32_t CC_THISCALL S4R_CNetGame_SendNetMessage(game::net::CNetGame *self, uint32_t type, uint32_t wParam, uint32_t lParam, uint32_t player); /* 0x57C880 (ret 0x10) */

/* 0x57C730 NetGame::Start (ret 0x10), rebuilt in CNetGame.cpp; the helpers it still calls are original, see there */
bool CC_THISCALL S4R_CNetGame_Start(game::net::CNetGame *self, bool localCreator, int messagePairFlag, int playerCount, const char *iniName);

#endif
