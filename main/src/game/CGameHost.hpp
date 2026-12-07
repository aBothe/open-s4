/* game/CGameHost.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CGAMEHOST_HPP
#define S4R_CGAMEHOST_HPP

#include "msvc6.h"
#include "engine/IEventEngine.hpp"

/* gamehost.cpp: the game's network session ("GameHost.cpp" of the original) */

/* an element of the list of a message stack: next, prev and an object with a virtual destructor-like
   function (slot 2) */
struct SMsgNode {
    SMsgNode *next, *prev;
    void    **object;
};

/* A stack of messages of one player (the name is a guess): a std::list in +8 / +0xC */
struct CMessageStack {
    char      pad0[8];
    SMsgNode  *head;  /* +0x08: the list's head node */
    int        count; /* +0x0C */
    int        state; /* +0x10 */
    uint8_t    flag;  /* +0x14: set for a player taken over by the computer */

    void Clear(); /* 0x57d720: remove and release all */
};

/* The message stacks of all players of the session (host + 0x14; the name is a guess): per channel (+0xC
   channels) one stack per player; also the tick counters of the session. */
struct CMessageStacks {
    char           pad0[0xC];
    int            channels;       /* +0x0C */
    /* +0x14: the stacks, [channel][player], 0x20 bytes per channel (up to the counters at +0x654) */
    CMessageStack **At(int channel, int player) { return (CMessageStack **)((char *)this + 0x14 + 0x20 * channel + 4 * player); }

    void ResetPlayer(int player);                /* 0x57e440 (ret 4): empty the player's stacks */
    void SetPlayerFlag(int player, uint8_t flag); /* 0x57e410 (ret 8): CMessageStack::flag in all channels */
    int  Tick() const { return *(const int *)((const char *)this + 0x654); }  /* used by CGameHost::Tick */
    int  Tick2() const { return *(const int *)((const char *)this + 0x658); }
};

/* a connected client of the session (RTTI CClient, vtable 0x603B98; 0x20 bytes) */
struct CClient {
    void   **vtable;  /* +0x00: slot 0 the destructor */
    uint8_t  b04;     /* +0x04 */
    char     pad5[3];
    unsigned address; /* +0x08: the network address */
    unsigned f0c, f10, f14, f18, f1c;

    bool MatchesAddress(unsigned addr) { return address == addr; } /* 0x572d80 (ret 4) */
};

/* the clients of the session (RTTI CClientList, vtable 0x603C74): a std::vector<CClient> in +8 / +0xC */
struct CClientList {
    char     pad0[8];
    CClient *first, *last;
    bool     Remove(unsigned addr); /* 0x5732f0 (ret 4): false when the client is not in the list */
};

/* The session object (RTTI CGameHost, vtable 0x603F64; at *(g_pNetGame + 8)) */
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

    bool  DropPlayer(unsigned addr);                       /* 0x579ab0 (ret 4): a player left the session */
    void  SendAsyncMessage(CEvn_Logic *ev, uint8_t mask);  /* 0x57a0e0 (ret 8): to the players of the mask */
    int   Tick2();                                         /* 0x57a2d0 */
    int   Tick();                                          /* 0x57a2e0 */
    bool  IsLocalAddress(unsigned addr);                   /* 0x57b360 (ret 4) */
    bool  SendGameResult(int value);                       /* 0x57bc80 (ret 4): to the game database (BBGC) */
    MsvcString *AddressText(MsvcString *out, unsigned addr); /* 0x5746c0 (ret 8) */
};

/* the object at g_pNetGame (the name is a guess): the session's front, its host at +8 */
class CNetGame {
public:
    char       pad0[8];
    CGameHost *host; /* +0x08 */
    MsvcString *AddressText(MsvcString *out, unsigned addr); /* 0x4ca690 (ret 8) */
    void        SendTo(CEvn_Event *ev, uint8_t mask);        /* 0x57ca90 (ret 8): to the players of the mask */
};

void CC_THISCALL S4R_CMessageStack_Clear(CMessageStack *self);
void CC_THISCALL S4R_CMessageStacks_ResetPlayer(CMessageStacks *self, int player);
void CC_THISCALL S4R_CMessageStacks_SetPlayerFlag(CMessageStacks *self, int player, uint8_t flag);
bool CC_THISCALL S4R_CClient_MatchesAddress(CClient *self, unsigned addr);
bool CC_THISCALL S4R_CClientList_Remove(CClientList *self, unsigned addr);
bool CC_THISCALL S4R_CGameHost_DropPlayer(CGameHost *self, unsigned addr);
void CC_THISCALL S4R_CGameHost_SendAsyncMessage(CGameHost *self, CEvn_Logic *ev, uint8_t mask);
int  CC_THISCALL S4R_CGameHost_Tick2(CGameHost *self);
int  CC_THISCALL S4R_CGameHost_Tick(CGameHost *self);
bool CC_THISCALL S4R_CGameHost_IsLocalAddress(CGameHost *self, unsigned addr);
bool CC_THISCALL S4R_CGameHost_SendGameResult(CGameHost *self, int value);
MsvcString *CC_THISCALL S4R_CGameHost_AddressText(CGameHost *self, MsvcString *out, unsigned addr);
MsvcString *CC_THISCALL S4R_CNetGame_AddressText(CNetGame *self, MsvcString *out, unsigned addr);
void CC_THISCALL S4R_CNetGame_SendTo(CNetGame *self, CEvn_Event *ev, uint8_t mask);

#endif
