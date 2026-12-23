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
    const void     *vptr;         /* +0x00: vtable 0x603F64 (CGameHost); the base class's 0x5D7608 after the destructor body */
    void           *handlerTable; /* +4: a pointer to a table of function pointers, filled by InstallHandlerTable; deleted by the body */
    uint8_t         isHost;        /* +0x08: this machine is the host */
    uint8_t         b09;           /* +0x09 */
    uint8_t         deliverAsync;  /* +0x0A: send asynchronous messages to the other players */
    char            padB[1];
    void           *sendTarget;    /* +0x0C: the object that the two message pairs go to (its class is not known yet) */
    CClientList    *clients;       /* +0x10 */
    CMessageStacks *stacks;        /* +0x14 */
    char            pad18[0x40 - 0x18];
    uint32_t        unk40;         /* +0x40: set to 0 by TickReady and by the tick paths (its use is not known) */
    void           *unk44;         /* +0x44: deleted by the destructor body (its use is not known) */
    void           *unk48;         /* +0x48: deleted by the destructor body (its use is not known) */
    char            pad4C[0x98 - 0x4C];
    void           *ownedPtr98[8]; /* +0x98..+0xB7: eight pointers the destructor body deletes (their use is not known) */
    char            padB8[0xC4 - 0xB8];
    void           *engine;        /* +0xC4: the network engine (INetworkEngine) */
    char            padC8[0x108 - 0xC8];
    uint8_t         refusesStart;  /* +0x108: NetGame::Start returns false while set (the name is a guess) */
    char            pad109[0x10C - 0x109];
    char            listBAlloc[4]; /* +0x10C: the std::list object of the second list (its allocator, padded) */
    void           *listBHead;     /* +0x110: the sentinel of that list (its element type is not known) */
    uint32_t        listBCount;    /* +0x114: its count */
    char            pad118[4];     /* +0x118: the std::list object of the queue (its allocator, padded) */
    /* +0x11C: the sentinel of the queue of events (QueueEvent appends at its prev); +0x120: the count of the queue */
    struct QueueNode {
        QueueNode *next;     /* +0x00 */
        QueueNode *prev;     /* +0x04 */
        unsigned char event[0x20]; /* +0x08: a copy of the whole CEvn_Logic (0x57C0B0), with the vtable 0x603F70 */
    };
    QueueNode      *queueSentinel; /* +0x11C */
    uint32_t        queueCount;    /* +0x120 */

    bool  DropPlayer(unsigned addr);                       /* 0x579ab0 (ret 4): a player left the session */
    void  SendAsyncMessage(engine::CEvn_Logic *ev, uint8_t mask);  /* 0x57a0e0 (ret 8): to the players of the mask */
    int   Tick2();                                         /* 0x57a2d0 */
    int   Tick();                                          /* 0x57a2e0 */
    bool  IsLocalAddress(unsigned addr);                   /* 0x57b360 (ret 4) */
    /* 0x57B320 (thiscall, no stack argument; plain ret): slot 4 of the network engine, the address of this machine; the
       result is returned as the engine gives it (eax). Without a host the engine is read at +0xC4 as the listing does. */
    uint32_t LocalAddress();
    /* 0x574680 (thiscall, one stack argument: flag; ret 4): sends 0x3F4 when flag is nonzero, else 0x3EF, to sendTarget
       through S4R_ListDispatch (0x59BAB0) with the second argument 0; returns true (al = 1) */
    bool  SendMessagePairA(uint32_t flag);
    /* 0x5795E0 (thiscall, one stack argument: flag; ret 4): sends 0x3F8 when flag is nonzero, else 0x3F0; returns true */
    bool  SendMessagePairB(uint32_t flag);
    bool  SendGameResult(int value);                       /* 0x57bc80 (ret 4): to the game database (BBGC) */
    /* 0x57BF60 (thiscall, one stack argument: the delay; ret 4): the message stacks (+0x14) get CMessageStacks::SetTimers with the
       player count of the game settings (+0x58) and the delay. Returns what SetTimers returns (0 after its loop, or the
       count when the count is not positive). NetSaveDone of CNetGame calls it. */
    int   SetStackTimers(uint32_t delay);
    /* 0x57A050 (thiscall, one stack argument: the event; ret 4; returns eax): a computer player (type 2 or 3) of the event's
       sender gets the event in the message stacks (0x57DF40, its eax is returned as it is). Any other event is appended to the
       queue at +0x11C, and the result is (count + 1) with the low byte set to 1 (the eax of the original). */
    uint32_t QueueEvent(engine::CEvn_Logic *ev);
    /* 0x57A2F0 (thiscall, one stack argument: out; ret 4; returns out): the message stacks (+0x14) fill out through their 0x57DFD0
       (not rebuilt; its result is not used). */
    engine::CEvn_Logic *NextEvent(engine::CEvn_Logic *out);
    /* 0x57C070 (thiscall, two stack arguments: out, node; ret 8; returns out): erases node from the queue (the list object at +0x118:
       its count is queueCount). The neighbours are linked to each other, the node's payload (node + 8) gets its slot 2 call with flag 0,
       the node is deleted, the count goes down; *out gets the node's old next. */
    QueueNode **EraseQueueNode(QueueNode **out, QueueNode *node);
    /* 0x57BFD0 (thiscall, two stack arguments: out, node; ret 8; returns out): the same erase for the second list (the object at +0x10C:
       its count is listBCount). The node is deleted without a payload call; *out gets its old next. */
    void **EraseListBNode(void **out, void *node);
    /* 0x57B090 (thiscall, no stack argument; ret 0; the eax of the original is not kept, its callers ignore it): with
       deliverAsync clear, the engine gets an event 0x19 (no data; the name is a guess); otherwise the sendTarget gets
       S4R_ListDispatch (0x3FC, 0). */
    void  SendTickEvent();
    /* 0x579640 (thiscall, one stack argument: commit; ret 4; returns al): whether the next game tick can run (CStateGame_Run.cpp
       asks twice: without commit, then with it). The message stacks (+0x14) decide; with commit the two counters of the stacks
       go up by one. The callee 0x579DE0 and 0x579750 are not rebuilt (CGameHost.cpp). */
    bool  TickReady(bool commit);
    /* 0x4D3160 (cdecl, no arguments; ret 0; eax result): the AI level, the global at 0x7B8DF8. The map generation reads it through
       this getter (the meaning of the value: the level that the game setup uses, see CGameHost.cpp). */
    static int CC_CDECL AILevel();
    msvc6::MsvcString *AddressText(msvc6::MsvcString *out, unsigned addr); /* 0x5746c0 (ret 8) */
    /* 0x574270 (vtable slot 0; thiscall, one stack argument; ret 4; returns this): the deleting destructor. It calls
       DestructBody, then deletes the object (operator delete at 0x5AFEF6) when bit 0 of flags is set. */
    CGameHost *DeletingDestructor(uint8_t flags);
    /* 0x574510 (thiscall, no argument; ret 0): the body of the destructor: the stacks, the client list, the send target, the engine,
       the eight pointers, the two lists (their nodes are erased by 0x57C070 and 0x57BFD0), then the base's handler table. Its
       C++ exception frame (cleanup only) is not reproduced. */
    void  DestructBody();
    /* 0x574290 (vtable slot 1; thiscall, no stack argument; plain ret; returns the table pointer in eax): stores 51
       function addresses into the table at this+4 (see CGameHost.cpp). The name is a guess. */
    void *InstallHandlerTable();
};
}

int  CC_CDECL S4R_CGameHost_AILevel(); /* 0x4D3160 */
game::net::CGameHost *CC_THISCALL S4R_CGameHost_DeletingDestructor(game::net::CGameHost *self, uint8_t flags); /* 0x574270 */
void *CC_THISCALL S4R_CGameHost_InstallHandlerTable(game::net::CGameHost *self); /* 0x574290 */
bool CC_THISCALL S4R_CGameHost_DropPlayer(game::net::CGameHost *self, unsigned addr);
void CC_THISCALL S4R_CGameHost_SendAsyncMessage(game::net::CGameHost *self, engine::CEvn_Logic *ev, uint8_t mask);
int  CC_THISCALL S4R_CGameHost_Tick2(game::net::CGameHost *self);
int  CC_THISCALL S4R_CGameHost_Tick(game::net::CGameHost *self);
bool CC_THISCALL S4R_CGameHost_IsLocalAddress(game::net::CGameHost *self, unsigned addr);
bool CC_THISCALL S4R_CGameHost_SendGameResult(game::net::CGameHost *self, int value);
engine::CEvn_Logic *CC_THISCALL S4R_CGameHost_NextEvent(game::net::CGameHost *self, engine::CEvn_Logic *out); /* 0x57a2f0 (ret 4) */
game::net::CGameHost::QueueNode **CC_THISCALL S4R_CGameHost_EraseQueueNode(game::net::CGameHost *self, game::net::CGameHost::QueueNode **out,
                                                                          game::net::CGameHost::QueueNode *node); /* 0x57c070 (ret 8) */
void **CC_THISCALL S4R_CGameHost_EraseListBNode(game::net::CGameHost *self, void **out, void *node); /* 0x57bfd0 (ret 8) */
msvc6::MsvcString *CC_THISCALL S4R_CGameHost_AddressText(game::net::CGameHost *self, msvc6::MsvcString *out, unsigned addr);
bool CC_THISCALL S4R_CGameHost_SetStacksOnce(game::net::CGameHost *self, game::net::CMessageStacks *stacks); /* 0x579620 (ret 4) */
uint32_t CC_THISCALL S4R_CGameHost_LocalAddress(game::net::CGameHost *self);                  /* 0x57B320 */
bool CC_THISCALL S4R_CGameHost_SendMessagePairA(game::net::CGameHost *self, uint32_t flag);   /* 0x574680 (ret 4) */
bool CC_THISCALL S4R_CGameHost_SendMessagePairB(game::net::CGameHost *self, uint32_t flag);   /* 0x5795E0 (ret 4) */
int  CC_THISCALL S4R_CGameHost_SetStackTimers(game::net::CGameHost *self, uint32_t delay);     /* 0x57BF60 (ret 4) */
uint32_t CC_THISCALL S4R_CGameHost_QueueEvent(game::net::CGameHost *self, engine::CEvn_Logic *ev); /* 0x57A050 (ret 4) */
void CC_THISCALL S4R_CGameHost_SendTickEvent(game::net::CGameHost *self);                       /* 0x57B090 (ret 0) */
bool CC_THISCALL S4R_CGameHost_TickReady(game::net::CGameHost *self, uint8_t commit);         /* 0x579640 (ret 4) */
void CC_THISCALL S4R_CGameHost_DestructBody(game::net::CGameHost *self);                        /* 0x574510 (ret 0) */

#endif
