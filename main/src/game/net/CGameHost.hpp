/* game/net/CGameHost.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CGAMEHOST_HPP
#define S4R_CGAMEHOST_HPP

#include "config/ConfigVariables.hpp"
#include "msvc6.h"
#include "msvc6_string.h"
#include "engine/IEventEngine.hpp"
#include "game/net/CClientList.hpp"
#include "game/net/CMessageStacks.hpp"
#include "game/net/SSlotRequest.hpp"
#include "game/net/SLobbyRecord.hpp"
#include "WrapperTrace.hpp"

/* CGameHost.cpp */

/* The session object (RTTI CGameHost, vtable 0x603F64; at *(g_pNetGame + 8)) */
namespace game::net {
class CGameHost {
public:
    /* the game host of the process (0xA31BF8), written only by Construct (0x574174); NULL without a network game */
    static CGameHost *&Current() { static CGameHost *current; return current; } /* 0xA31BF8 */

    const void     *vptr;         /* +0x00: vtable 0x603F64 (CGameHost); the base class's 0x5D7608 after the destructor body */
    void           *handlerTable; /* +4: a pointer to a table of function pointers, filled by InstallHandlerTable; deleted by the body */
    uint8_t         isHost;        /* +0x08: this machine is the host */
    uint8_t         b09;           /* +0x09 */
    uint8_t         deliverAsync;  /* +0x0A: send asynchronous messages to the other players */
    char            padB[1];
    void           *sendTarget;    /* +0x0C: the object that the two message pairs go to (its class is not known yet) */
    CClientList    *clients;       /* +0x10 */
    CMessageStacks *stacks;        /* +0x14 */
    /* +0x18..+0x38: the time stamps (timeGetTime) and counters of Poll (names follow the traces) */
    uint32_t        notReadyStamp;      /* +0x18 */
    char            pad1C[0x20 - 0x1C];
    uint32_t        lobbyStamp20;       /* +0x20: a timeGetTime stamp read by CheckLobbyTimeouts (the name is a guess) */
    uint32_t        unk24;              /* +0x24: zeroed by Construct */
    uint32_t        loginStamp;         /* +0x28: the last resend of the login */
    uint32_t        loginRetries;       /* +0x2C */
    uint32_t        startTickStamp;     /* +0x30 */
    uint32_t        lobbyMissingStamp;  /* +0x34 */
    uint32_t        lobbyRequestStamp;  /* +0x38: not set by Construct */
    uint8_t         unk3C;              /* +0x3C */
    char            pad3D[3];
    uint32_t        unk40;         /* +0x40: set to 0 by TickReady and by the tick paths (its use is not known) */
    void           *unk44;         /* +0x44: deleted by the destructor body (its use is not known) */
    void           *unk48;         /* +0x48: deleted by the destructor body (its use is not known) */
    uint8_t         unk4C, unk4D;  /* +0x4C, +0x4D: zeroed by Construct */
    char            pad4E[2];
    uint32_t        unk50;         /* +0x50 */
    uint32_t        unk54;         /* +0x54 */
    uint32_t        unk58[8];      /* +0x58: zeroed by Construct */
    uint32_t        unk78[8];      /* +0x78: zeroed by Construct */
    void           *ownedPtr98[8]; /* +0x98..+0xB7: eight pointers the destructor body deletes (their use is not known) */
    uint32_t        unkB8, unkBC;  /* +0xB8 */
    uint32_t        waitStamp;     /* +0xC0: the last "Waiting for Player" message of WaitForPlayers */
    void           *engine;        /* +0xC4: the network engine (INetworkEngine) */
    int32_t         syncSum[8];    /* +0xC8: per player, the numerator of Poll's ratio (the name is a guess) */
    int32_t         syncSamples[8]; /* +0xE8: per player, its denominator; above 0x14 the ratio is judged */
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
    /* +0x124: the packet 0x41E that FlushEventQueue builds (the bytes to the end of the object) */
    struct __attribute__((packed)) QueuePacket {
        uint16_t id;          /* +0x124 */
        uint32_t eventCount;  /* +0x126: the low four bits are written */
        uint8_t  playerIndex; /* +0x12A: the low four bits are written */
        uint32_t tick;        /* +0x12B */
        uint8_t  events[0x4F0 - 0x12F]; /* +0x12F: the events (0x20 bytes each, then their data) */
    } packet;

    /* 0x573B00 (thiscall, one stack argument: deliverAsync; ret 4; returns this): the constructor body */
    CGameHost *Construct(bool async);
    /* 0x574970 (thiscall, no argument; plain ret; returns al): the lobby's poll (sync judging of the players, the
       timeouts of the start); true when there is nothing to do, else false */
    bool  Poll();
    /* 0x575100 (thiscall, no argument; plain ret): the receive step of Poll, called before the engine check. It pops the
       engine's messages and handles each one by kind (CGameHost_Receive.cpp) */
    void  ReceiveMessages();
    /* 0x579DE0 (thiscall, no argument; plain ret; al = 1): the queued events go to the message stacks and, with
       deliverAsync, to the other players */
    bool  FlushEventQueue();
    /* 0x579750 (thiscall, one stack argument: the player mask; ret 4): waits for or kicks the players of the mask */
    void  WaitForPlayers(uint32_t mask);
    /* +8 of the send target (an event list): the state number that Poll tests */
    int   SendState() const { return *reinterpret_cast<const int *>(static_cast<const uint8_t *>(sendTarget) + 8); }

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
    /* 0x5754c0 (thiscall, one stack argument: the ini file name; ret 4; returns al = 1): reads the net game ini file */
    bool  LoadIni(const char *iniName);
    /* the game database connection (BBGC), or NULL: the pointer variable at 0xA31AF0 (reference: the session assigns it) */
    static void *&DatabaseConnection() { static void *connection; return connection; } /* 0xA31AF0 */
    /* the timeouts of the host, in milliseconds, and the ratio threshold of the sync test. Names are by use (the readers are the
       functions named in their comments in CGameHost_Session.cpp; no string or RTTI names them). */
    /* login: the give-up count is this value / 1000 retries of one second (0xA31BD0) */
    static int32_t &LoginTimeoutMs() { return ::config::ConfigVariables::Value(::config::ConfigVariable::NETWORK_AfterLobbyConnectTimeout); }
    /* the wait after a lobby request (Poll, state 0x28), also the wait before the game starts (states 0x1E and 0x12) (0xA31BC0) */
    static uint32_t &RequestTimeoutMs() { return reinterpret_cast<uint32_t &>(::config::ConfigVariables::Value(::config::ConfigVariable::NETWORK_NotReadyGameStartTimeout)); }
    /* the wait in state 0x1B before the start is dispatched (0xA31B20) */
    static uint32_t &StartTickTimeoutMs() { return reinterpret_cast<uint32_t &>(::config::ConfigVariables::Value(::config::ConfigVariable::NETWORK_ClientWaitingStartTickTimeout)); }
    /* the wait in state 0xF before the missing lobby is dispatched (0xA31B10) */
    static uint32_t &LobbyMissingTimeoutMs() { return reinterpret_cast<uint32_t &>(::config::ConfigVariables::Value(::config::ConfigVariable::NETWORK_HostWaitAfterLobbyForClientsTimeout)); }
    /* the interval of StartGameStep, and the silence of a client before it is removed in CheckLobbyTimeouts (0xA31BB0) */
    static uint32_t &ClientIntervalMs() { return reinterpret_cast<uint32_t &>(::config::ConfigVariables::Value(::config::ConfigVariable::NETWORK_ClientTimeOut)); }
    /* the time a missing player is kept before he is dropped in WaitForPlayers (0xA31B60) */
    static uint32_t &KickTimeoutMs() { return reinterpret_cast<uint32_t &>(::config::ConfigVariables::Value(::config::ConfigVariable::NETWORK_NotReadyKickDelay)); }
    /* the time before "Waiting for Player" is shown in WaitForPlayers (0xA31BA0) */
    static uint32_t &WaitNoticeTimeoutMs() { return reinterpret_cast<uint32_t &>(::config::ConfigVariables::Value(::config::ConfigVariable::NETWORK_NotReadyWarnDelay)); }
    /* the time between two "Waiting for Player" messages (0xA31B40) */
    static uint32_t &WaitNoticeRepeatMs() { return reinterpret_cast<uint32_t &>(::config::ConfigVariables::Value(::config::ConfigVariable::NETWORK_NotReadyWarnAgainDelay)); }
    /* the ratio of JudgeRatio's first test: 3.0 (the fcoms constant of the listing, 0x603F7C) */
    static const float &RatioThreshold() { static const float value = 0x1.8000000000000p+1f; /* 3 */ return value; }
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

    /* the node of the second list (0x174-byte blocks, the sentinel included): next and prev first, then the record of 0x169 bytes at +8
       (the caller's buffer). Packed: the stamp at +0x0D is not aligned. The record's byte +0x163 is read by 0x57BD70 (its name is not known). */
    struct __attribute__((packed)) ListBNode {
        ListBNode *next;            /* +0x00 */
        ListBNode *prev;            /* +0x04 */
        uint32_t   key;             /* +0x08: the first dword of the record; QueueListB looks a node up by it */
        uint8_t    recordB4;        /* +0x0C: the record's byte 4 */
        uint32_t   stamp;           /* +0x0D: the record's bytes 5..8, the timeGetTime() written by the caller; ExpireListB reads it */
        uint8_t    recordRest[0x169 - 9]; /* +0x11..+0x170: the rest of the record */
    };

    /* 0x5773C0 (thiscall, one stack argument: the record; ret 4; returns al = 1): 0x57BD70 tests the record first; when it is false
       nothing else happens. Else the list is searched for the record's key: a node with that key is replaced in place by a new node
       that takes the record (the old node is deleted, the count stays); otherwise a new node is appended at the end and the count goes up.
       Both paths then call 0x57D0E0. */
    bool QueueListB(const uint8_t *record);
    /* 0x5774C0 (thiscall, no argument; plain ret): the nodes of the second list whose stamp + 6000 is before timeGetTime() are unlinked
       and deleted (count down); when one was deleted, 0x57D0E0 is called. The original continues the sweep at the second node of the
       list after a deletion (the first node is not tested in that pass); kept. */
    void ExpireListB();
    /* 0x578EC0 (thiscall, no arguments; ret 0; returns eax): the first slot below the player count (CGameSettings::m_playerCount,
       read again every pass) whose address (m_address) the engine's slot 15 accepts as local; -1 when none, or when the count is
       not positive. Its name is a guess. */
    int32_t FindLocalSlot();
    /* 0x57B130 (thiscall, six stack arguments: kind, payload, payloadLen, extra, extraLen, sendMode; ret 0x18): without deliverAsync
       nothing happens. Else a message is built: the word kind (low 16 bits), then payloadLen bytes of payload, then extraLen bytes of
       extra (a null pointer skips its copy). Its flag is 0 for the kinds 0x41F, 3 and 0x410, else 1. For every client the engine's
       slot 8 gets (address, 0xC21, the message, payloadLen + extraLen + 2, sendMode, flag). The name is a guess. */
    void  SendToEachClient(int32_t kind, const void *payload, uint32_t payloadLen, const void *extra, uint32_t extraLen, uint32_t sendMode);
    /* 0x57E9C0 (cdecl, no arguments; ret 0; returns eax): null without WSAStartup (the slot 0xA3246C is null); else a block of
       0x11AC bytes whose constructor 0x57EA30 (thiscall, no arguments; returns the block) gives the result. The listing's SEH frame
       only cleans up when the constructor throws; the normal path is ported. */
    static void *CreateEngine();
    /* 0x57D3B0 and 0x57D3F0 (cdecl, one argument: the request; ret 0): the request (messages 0x41C and 0x420) goes to the
       own send target when this machine is the host, else to the host. A null request or a negative slot is dropped. */
    static void CC_CDECL SendSlotRequest(const SSlotRequest *request);
    static void CC_CDECL SendSlotValueRequest(const SSlotRequest *request);
    /* 0x57B250 (thiscall, six stack arguments: kind, payload, payloadLen, extra, extraLen, sendMode; ret 0x18): the SendToEachClient
       shape without the deliverAsync test and the client loop; one packet to the host address (m_hostAddress). See CGameHost_Mid.cpp. */
    void  SendToHostAddress(int32_t kind, const void *payload, uint32_t payloadLen, const void *extra, uint32_t extraLen, uint32_t sendMode);
    /* the handler table entries 0x5778A0 (slot 0xB8), 0x577970 (0xE4), 0x577A20 (0xE8) and 0x57B400 (0x100): thiscall, one stack argument
       that is not read, ret 4, al = 1. The body pushes the message box state (0x4DC020 with the text id) and a second state onto the
       state list and sets the list-changed flag. The names are guesses from the text ids. See CGameHost_Mid.cpp. */
    bool  OnShowMessage96A(const void *arg);
    bool  OnShowMessage96C(const void *arg);
    bool  OnShowMessage96E(const void *arg);
    bool  OnShowMessage9BE(const void *arg);
    /* 0x57A5C0 (handler table slot 0x48; thiscall, one stack argument that is not read, ret 4, al = 1): when deliverAsync is set,
       SendToEachClient(0x3F9) runs once per client (each call sends to all clients: a bug of the original, kept); then the message
       stacks are made again (RebuildStacksAndNotify in CGameHost_Mid.cpp). The name is a guess. */
    bool  OnStacksResetAndSend3F9(const void *arg);
    /* 0x57A970 (handler table slot 0x68; thiscall, one stack argument that is not read, ret 4, al = 1): the message stacks are made
       again and the event 0x18 is sent (RebuildStacksAndNotify in CGameHost_Mid.cpp). The name is a guess. */
    bool  OnStacksReset(const void *arg);
    /* 0x579260 (handler table slot 0x20; thiscall, one stack argument that is not read, ret 4; always false): the database report of the
       player's clan (proc_addtogame_playerclan through the database connection's slot 3). The name is a guess. See CGameHost_Mid.cpp. */
    bool  OnReportPlayerClan(const void *arg);
    /* 0x57AE70 (handler table slot 0x104; thiscall, one stack argument: the message; ret 4; al = 1): the event packet of a player (the
       events are built in place in the message, see CGameHost_Mid.cpp). The name is a guess. */
    bool  OnEventPacket(const void *message);
    /* 0x57AF90 (handler table slot 0xBC; thiscall, one stack argument: the record; ret 4; al = 1): copies the record to the global
       buffer at 0xA3129C and sends an event built from its globals (see CGameHost_Mid.cpp). The name is a guess. */
    bool  OnRecordEvent(const void *record);
    uint32_t ReceivedPayloadLength(); /* 0x5746B0 */
    /* 0x579490 (thiscall, no arguments; ret 0; always true): see CGameHost_Session.cpp. The send target in state 5, and the stamp +0x24
       (set to now when zero) older than the interval 0xA31BB0: the stamp is set, two states are pushed through PushStateInlined
       (0x4DC020 with 0x972, then 0x4CBEF0 with 0), the flag 0x7B93DC is set, the engine's slot 13 forgets the first client, and the
       CGameSettings at 0x7B65C0 is destroyed, deleted and its pointer cleared. The name is a guess. */
    bool  StartGameStep();
    /* 0x574F20 (thiscall, no arguments; plain ret): in send-target state 3 only. 0x575080 runs first; a lobby stamp (+0x20) older
       than 8 s dispatches 0x40B. Then each client whose stamp (+0xC, set to now when zero) is older than the interval at 0xA31BB0
       is traced, forgotten by the engine, its slot claimed (-1) and removed; the scan restarts at index 1. Changes dispatch 0x403
       after RedrawStep (0x57D300), and unkB8 dispatches 0x412. */
    void  CheckLobbyTimeouts();
    /* 0x575080 (thiscall, no arguments; plain ret): the lobby ping, run first by CheckLobbyTimeouts. When the stamp +0x24 is zero or
       older than 1 s (0x3E8), a 6-byte message (the word 3, then the time) goes to every client through the engine's slot 8
       (address, 0xC21, the message, 6, sendMode 0, flag 1), and the stamp is set to the time after the loop. Else nothing happens.
       The name is a guess. */
    void  SendLobbyPing();
    /* 0x57B090 (thiscall, no stack argument; ret 0; the eax of the original is not kept, its callers ignore it): with
       deliverAsync clear, the engine gets an event 0x19 (no data; the name is a guess); otherwise the sendTarget gets
       S4R_ListDispatch (0x3FC, 0). */
    void  SendTickEvent();
    /* 0x579640 (thiscall, one stack argument: commit; ret 4; returns al): whether the next game tick can run (CStateGame_Run.cpp
       asks twice: without commit, then with it). The message stacks (+0x14) decide; with commit the two counters of the stacks
       go up by one (FlushEventQueue and WaitForPlayers are its callees). */
    bool  TickReady(bool commit);
    /* 0x4D3160 (cdecl, no arguments; ret 0; eax result): the AI level, the global at 0x7B8DF8. The map generation reads it through
       this getter (the meaning of the value: the level that the game setup uses, see CGameHost.cpp). */
    static int CC_CDECL AILevel();
    msvc6::MsvcString *AddressText(msvc6::MsvcString *out, unsigned addr); /* 0x5746c0 (ret 8) */
    /* 0x574270 (vtable slot 0; thiscall, one stack argument; ret 4; returns this): the deleting destructor. It calls
       DestructBody, then deletes the object (operator delete at 0x5AFEF6) when bit 0 of flags is set. */
    __attribute__((noinline)) CGameHost *DeletingDestructor(uint8_t flags);
    /* vtable slot 0 (thiscall, one argument: the flags; ret 4): DeletingDestructor */
    void CallDeletingDestructor(uint32_t flags) /* slot 0: the only body; result unused */
    {
        S4R_COUNT_WRAPPER(CGameHost_DeletingDestructor);
        if (S4R_WRAPPER_VIRTUAL(CGameHost_DeletingDestructor))
            reinterpret_cast<void (CC_THISCALL *)(void *, uint32_t)>(VFUNC(this, 0))(this, flags);
        else
            DeletingDestructor(static_cast<uint8_t>(flags));
    }
    /* 0x574510 (thiscall, no argument; ret 0): the body of the destructor: the stacks, the client list, the send target, the engine,
       the eight pointers, the two lists (their nodes are erased by 0x57C070 and 0x57BFD0), then the base's handler table. Its
       C++ exception frame (cleanup only) is not reproduced. */
    void  DestructBody();
    /* 0x574290 (vtable slot 1; thiscall, no stack argument; plain ret; returns the table pointer in eax): stores 51
       function addresses into the table at this+4 (see CGameHost.cpp). The name is a guess. */
    void *InstallHandlerTable();

    /* Message handlers of the handler table (installed by InstallHandlerTable). Each takes one stack argument (the event
       or its player byte), ret 4, and returns al. The names are guesses from their bodies; the table slots are not named. */
    /* 0x574500 (table slot 0x90): al = 1, the argument is not read */
    bool OnAcceptIgnored(const void *arg);
    /* 0x575430: al = 1, the argument is not read */
    bool OnAcceptIgnoredB(const void *arg);
    /* 0x575440: isHost = 1 (+8), al = 1 */
    bool OnSetHostFlag(const void *arg);
    /* 0x577040: isHost = 1 (+8), then 0x3F1 to sendTarget through S4R_ListForward (with 0); al = 1 */
    bool OnHostAnnounce(const void *arg);
    /* 0x577060: b09 = 1 (+9), then 0x3F2 to sendTarget through S4R_ListForward (with 0); al = 1 */
    bool OnReadyFlagA(const void *arg);
    /* 0x577080: the same body as OnReadyFlagA */
    bool OnReadyFlagB(const void *arg);
    /* 0x579610: al = 0, the argument is not read */
    bool OnRejectIgnored(const void *arg);
    /* 0x57A960: al = 1, the argument is not read */
    bool OnAcceptIgnoredC(const void *arg);
    /* 0x57B080: al = 1, the argument is not read */
    bool OnAcceptIgnoredD(const void *arg);
    /* 0x577E50: calls the original 0x577ED0 (thiscall, one argument, ret 4) with flag 0 (not rebuilt); al = 1 */
    bool OnRefreshSlots(const void *arg);
    /* 0x577950: calls SendToHostAddress (0x57B250, thiscall, six stack arguments, ret 0x18) with kind 0x417, no payload,
       no extra and sendMode 1; al = 1 */
    bool OnSendToEachClient417(const void *arg);
    /* 0x57AA90: the same as OnSendToEachClient417 with kind 0x3FA */
    bool OnSendToEachClient3FA(const void *arg);
    /* 0x579350: when deliverAsync is set, 0x577ED0 (original) is called with flag 1 and the clients are erased from the front
       (EraseAt(0)) while the list holds a whole client; then 0x3F4 (deliverAsync) or 0x3F5 goes to sendTarget through
       S4R_ListForward (with 0); al = 1 */
    bool OnStartLobbyMsg(const void *arg);
    /* 0x579DA0: the stamp (+0x18 of the stacks) of every channel from 1 up to the channel count, for the player byte the
       argument points to (a signed byte), is set to timeGetTime(); al = 1 */
    bool StampPlayerStacks(const int8_t *player);
    /* 0x577D50: a client leaves: the engine's slot 9 gives its address, the settings claim it (ClaimSlot with -1), the engine's
       slot 13 forgets it, the list removes it (when that fails, the engine's name of the address is traced), then RedrawStep;
       al = 1 (the argument is not read) */
    bool OnClientGone(const void *arg);
    /* 0x577E60 (handler; thiscall, one stack argument (not read); ret 4; al = 1): a 0x40A message per slot below m_playerCount
       (the index byte, then m_258 as a dword) through SendToEachClient; the lobby stamp (+0x20) becomes now. Name is a guess. */
    bool OnSendPlayerAddresses(const void *arg);
    /* 0x5770A0 (handler; thiscall, one stack argument: the address, 0 for all; ret 4; al = 1): traces the host search, sends the word
       0x3E8 through the engine's slot 8, then ExpireListB. Name is a guess. */
    bool OnStartHostSearch(uint32_t address);
    /* 0x57ACD0 (handler; thiscall, one stack argument: a 5-byte record; ret 4; al = 1): SetStateAt(tick, player, state) from the record,
       then syncSum[player] += tick - Tick2() and syncSamples[player]++. Name is a guess. */
    bool OnSyncReportA(const uint8_t *record);
    /* 0x57AD40 (handler; thiscall, one stack argument: a 5-byte record (byte 4 = player, 1 based); ret 4; al = 1): when HasStateAt
       holds nothing happens, else SetStateAt(tick, slot, 0) and the sums of the slot go on as in OnSyncReportA. Name is a guess. */
    bool OnSyncReportB(const uint8_t *record);
    /* 0x57B380 (handler; thiscall, one stack argument: the slot; ret 4; al = 1): slot 13 forgets the slot's address, ClaimSlot with -1,
       the client list removes it, m_isFreeSlot of the slot becomes 1, a 0x41D message goes to the address, then RedrawStep. Name is a guess. */
    bool OnRemoveSlot(uint32_t slot);
    /* the body of 0x57A710 and 0x57AAB0: the engine's slot 14 (no argument), then an event 0x19 to the event engine (SendAMessage) */
    void EngineEventAfterSlot14();
    /* 0x57A710 (handler; thiscall, one stack argument (not read); ret 4; al = 1): EngineEventAfterSlot14. Name is a guess. */
    bool OnEngineEventA(const void *arg);
    /* 0x57AAB0 (handler; thiscall, one stack argument (not read); ret 4; al = 1): EngineEventAfterSlot14. Name is a guess. */
    bool OnEngineEventB(const void *arg);
    /* 0x579D60 (handler table slot 0xC0; thiscall, one stack argument that is not read; ret 4; al = 1): the engine's slot 9 gives the
       address, then the one-byte message (the local player's index, 0-based) goes there through the engine's slot 8 (kind 0xC21). */
    bool OnSendLocalPlayerIndex(const void *arg);
    /* 0x578D10 (handler table slot 0xAC; thiscall, one stack argument: the record; ret 4; al = 1): the record's index byte (byte 0)
       and the dword after it (bytes 1..4) go to settings m_258[index], then RedrawStep. The name is a guess. */
    bool OnSetSlotAddress(const void *record);
    /* 0x4CCCF0 (thiscall, the name as one argument by value; ret 0x10; returns eax): a text of the name (shared when possible, else a
     * copy) goes to the engine's slot 16 (CSimpleNet::ConvertAddressString, the inet_addr conversion), which releases that copy; then
     * the name is released here. The name is a guess from the slot. */
    uint32_t ResolveNameThroughEngine(msvc6::MsvcString name);
    /* 0x57A7A0 (handler table slot 0x5C; thiscall, one stack argument (the mode); ret 4; al = 1): mode 1 sends the join record
       (SJoinRecord, kind 0x3F5) to the host; any other mode refreshes the client list from the settings' player addresses.
       The name is a guess. See CGameHost_JoinRecord.cpp. */
    bool OnJoinRecord(const void *mode);
    /* 0x577AD0 (handler table slot 0x9C; thiscall, one stack argument: the payload pointer; ret 4; al = 1): a client's join record
       (SJoinRecord, ReceivedPayloadLength bytes) is checked against the versions, seated and listed. See CGameHost_JoinRequest.cpp. */
    bool OnJoinRequest(const void *payload);
    /* 0x577540 (handler table key 0xA0; thiscall, one stack argument: the index of a list-B node; ret 4; al = 1): the node's record
       becomes the new host: settings, a kind 0x3FF message to the first client, a trace. See CGameHost_NewHostRecord.cpp.
       The name is a guess from the trace "Got new Host". */
    bool OnNewHostRecord(uint32_t index);
    /* 0x578F10 (handler table slot 0xB4; thiscall, one stack argument: the record; ret 4; al = 1): the record (0x100 bytes at most) holds a
       name (wide, 0x40 bytes) and a text (wide, from byte 0x40). A host sends it to every client (0x40C, 0x100 bytes, sendMode 1); the
       line is then shown by CStateLobbyGameSettings::ShowNamedLine. The name is a guess. */
    bool OnChatLine(const void *record);
    /* 0x578D70 (handler table slot 0xF4; thiscall, one stack argument: the text; ret 4; al = 1): the chat line of the local player.
       The record of OnChatLine is built (the player name at 0, the text from byte 0x40) and sent with kind 0x40C (0x100 bytes,
       sendMode 1): a host sends it to every client and shows the line, the others send it to the host. The name is a guess. */
    bool OnSendChatText(const wchar_t *text);
    /* 0x57ADC0 (handler table slot 0x84; thiscall, one stack argument: the record; ret 4; al = 1): the record (ReceivedPayloadLength bytes)
       is copied to the event global at 0xA316C0 (a CEvn_Logic with the data behind it); the data block is copied when logic18 is set; the
       event goes to AddEvent unless HasQueuedMessage holds and the sender's channel-0 stack has flag 0. The name is a guess. */
    bool OnSingleEventRecord(const void *record);
    /* 0x577120 (handler table slot 0x8C; thiscall, one stack argument that is not read; ret 4; al = 1): builds the 0x162-byte game settings
       packet (kind 0x3FE, the name, the map file and the settings fields, see CGameHost_Mid.cpp) and sends it through the engine's slot 8. */
    bool OnSendGameSettings(const void *arg);
    /* 0x577DB0 (handler table slot 0xA4; thiscall, one stack argument that is not read; ret 4; al = 0): the second list is emptied
       (EraseListBNode per node), the state 0x4CD040 is pushed, the list-changed flag is set. The name is a guess. See CGameHost_Lobby.cpp. */
    bool OnClearListBAndPushState(const void *arg);
    /* 0x5793B0 (handler table slot 0x1C; thiscall, one stack argument: the message; ret 4; al = 1): the player count record of the
       lobby (0x578F90, openSlotCount, m_sessionPlayerCount). The name is a guess. See CGameHost_Lobby.cpp. */
    bool OnPlayerCountRecord(const void *message);
    /* 0x57B870 (handler table slot 0xF8; thiscall, one stack argument: the SSlotRequest; ret 4; al = 1): changes one setting of a
       player's slot (kind 0..9, see CGameHost_Lobby.cpp), then RedrawStep. The name is a guess. */
    bool OnSlotChangeRequest(const void *message);
    /* 0x5783F0 (handler table entry 0xD0; thiscall, one stack argument: the message, read only for its null test; ret 4; al = 1):
       a null argument sends the next map block of every slot with a buffer (or finishes the slot); otherwise the sender's slot gets
       its buffer, read from the map file. The name is a guess. See CGameHost_MapBlocks.cpp. */
    bool OnMapBlockRequest(const void *arg);
    /* 0x578840 (handler table entry 0xD4; thiscall, one stack argument: the record; ret 4; al = 1): a map block arrives; when all
       blocks are here the map file is written and the map is checked and loaded. The name is a guess. See CGameHost_MapBlocks.cpp. */
    bool OnMapBlockArrived(const void *record);
    /* 0x577260 (handler table entry 0x98; thiscall, one stack argument: the message; ret 4; al = 1): a 0x160-byte message becomes a
       record for QueueListB (the map check). The name is a guess. See CGameHost_MapCheck.cpp. */
    bool OnMapCheckRecord(const void *message);
    /* 0x578220 (handler table entry 0xA8; thiscall, one stack argument: the message; ret 4; al = 1): a lobby record, then the map check
       and the map download request. The name is a guess. See CGameHost_MapCheck.cpp. */
    bool OnSettingsRecord(const void *message);
    /* 0x57B4B0 (handler table slot 0x10C; thiscall, one stack argument: the SSlotSwapRequest; ret 4; al = 1): swaps the two
       slots' per-player data of the settings (the names too), then RedrawStep. Negative indexes change nothing. The name is a
       guess. See CGameHost_SlotSwap.cpp. */
    bool OnSwapSlots(const void *message);
    /* 0x578F90 (thiscall, one stack argument: the record; ret 4): unpacks a lobby player record into the game settings: the
       host address (when unset, the first client's address), the player's name (and name 2), the slot fields. Then RedrawStep.
       The name is a guess. See CGameHost_LobbyRecord.cpp. */
    void ApplyLobbyRecord(const SLobbyRecord *record);
    /* 0x577ED0 (thiscall, one stack argument: the deliver-async flag; ret 4): builds each player's SLobbyRecord from the settings
       and sends it to every client through SendToEachClient (kind 0x402, or 0x408 when the flag is set) */
    void SendLobbyPlayerRecords(uint32_t deliverAsync);
    /* 0x5747F0 (handler; thiscall, one stack argument that is not read; ret 4; al = 1): seats the local player (slot 0, with the
       host address) and then the computer players and free slots (SeatJoiningPlayer), then S4R_ListForward(sendTarget, 0x3F1, 0).
       Name is a guess. See CGameHost_SeatPlayers.cpp. */
    bool OnSeatPlayers(const void *arg);
    /* 0x57A310 (handler table slot 0x40; thiscall, one stack argument: the client's join record (the message); ret 4; al = 1).
       See CGameHost_JoinVersion.cpp. The name is a guess. */
    bool OnJoinRecordFromClient(const void *message);
    /* 0x57AB40 (handler table slot 0x7C; thiscall, one stack argument: null for this machine, else a client's message; ret 4;
       al = 1). See CGameHost_GameInit.cpp. The name is a guess. */
    bool OnGameInitFinished(const void *message);
};
static_assert(sizeof(CGameHost) == 0x4F0, "CGameHost: game_new(0x4F0) in NetGame::Start");
static_assert(offsetof(CGameHost, lobbyStamp20) == 0x20, "CGameHost::lobbyStamp20");
static_assert(offsetof(CGameHost, waitStamp) == 0xC0, "CGameHost::waitStamp");
static_assert(offsetof(CGameHost, engine) == 0xC4, "CGameHost::engine");
static_assert(offsetof(CGameHost, refusesStart) == 0x108, "CGameHost::refusesStart");
static_assert(offsetof(CGameHost, packet) == 0x124, "CGameHost::packet");
}

game::net::CGameHost *CC_THISCALL S4R_CGameHost_Construct(game::net::CGameHost *self, uint8_t async); /* 0x573B00 (ret 4) */
bool CC_THISCALL S4R_CGameHost_Poll(game::net::CGameHost *self);                                     /* 0x574970 (ret 0) */
bool CC_THISCALL S4R_CGameHost_FlushEventQueue(game::net::CGameHost *self);                          /* 0x579DE0 (ret 0) */
void CC_THISCALL S4R_CGameHost_WaitForPlayers(game::net::CGameHost *self, uint32_t mask);            /* 0x579750 (ret 4) */
void CC_THISCALL S4R_CGameHost_ApplyLobbyRecord(game::net::CGameHost *self, const game::net::SLobbyRecord *record); /* 0x578F90 (ret 4) */
void CC_THISCALL S4R_CGameHost_SendLobbyPlayerRecords(game::net::CGameHost *self, uint32_t deliverAsync); /* 0x577ED0 (ret 4) */
bool CC_THISCALL S4R_CGameHost_OnSeatPlayers(game::net::CGameHost *self, const void *arg); /* 0x5747F0 (ret 4) */
int32_t CC_THISCALL S4R_CGameHost_FindLocalSlot(game::net::CGameHost *self);                         /* 0x578EC0 (ret 0) */
void CC_THISCALL S4R_CGameHost_SendToEachClient(game::net::CGameHost *self, int32_t kind, const void *payload, uint32_t payloadLen,
                                                const void *extra, uint32_t extraLen, uint32_t sendMode); /* 0x57B130 (ret 0x18) */
void CC_THISCALL S4R_CGameHost_CheckLobbyTimeouts(game::net::CGameHost *self);                      /* 0x574F20 (ret 0) */
void CC_THISCALL S4R_CGameHost_SendLobbyPing(game::net::CGameHost *self);                           /* 0x575080 (ret 0) */
void *CC_CDECL S4R_CGameHost_CreateEngine();                                                        /* 0x57E9C0 (ret 0) */
bool CC_THISCALL S4R_CGameHost_StartGameStep(game::net::CGameHost *self);                           /* 0x579490 (ret 0) */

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
bool CC_THISCALL S4R_CGameHost_OnJoinRecordFromClient(game::net::CGameHost *self, const void *message); /* 0x57A310 (ret 4) */
bool CC_THISCALL S4R_CGameHost_OnGameInitFinished(game::net::CGameHost *self, const void *message);     /* 0x57AB40 (ret 4) */
bool CC_THISCALL S4R_CGameHost_QueueListB(game::net::CGameHost *self, const uint8_t *record); /* 0x5773c0 (ret 4) */
bool CC_THISCALL S4R_CGameHost_LoadIni(game::net::CGameHost *self, const char *iniName);      /* 0x5754c0 (ret 4) */
void CC_THISCALL S4R_CGameHost_ExpireListB(game::net::CGameHost *self);                       /* 0x5774c0 (plain ret) */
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
bool CC_THISCALL S4R_CGameHost_OnAcceptIgnored(game::net::CGameHost *self, const void *arg);    /* 0x574500 (ret 4) */
bool CC_THISCALL S4R_CGameHost_OnAcceptIgnoredB(game::net::CGameHost *self, const void *arg);   /* 0x575430 (ret 4) */
bool CC_THISCALL S4R_CGameHost_OnSetHostFlag(game::net::CGameHost *self, const void *arg);      /* 0x575440 (ret 4) */
bool CC_THISCALL S4R_CGameHost_OnHostAnnounce(game::net::CGameHost *self, const void *arg);     /* 0x577040 (ret 4) */
bool CC_THISCALL S4R_CGameHost_OnReadyFlagA(game::net::CGameHost *self, const void *arg);       /* 0x577060 (ret 4) */
bool CC_THISCALL S4R_CGameHost_OnReadyFlagB(game::net::CGameHost *self, const void *arg);       /* 0x577080 (ret 4) */
bool CC_THISCALL S4R_CGameHost_OnRejectIgnored(game::net::CGameHost *self, const void *arg);    /* 0x579610 (ret 4) */
bool CC_THISCALL S4R_CGameHost_OnAcceptIgnoredC(game::net::CGameHost *self, const void *arg);   /* 0x57A960 (ret 4) */
bool CC_THISCALL S4R_CGameHost_OnAcceptIgnoredD(game::net::CGameHost *self, const void *arg);   /* 0x57B080 (ret 4) */
bool CC_THISCALL S4R_CGameHost_OnRefreshSlots(game::net::CGameHost *self, const void *arg);     /* 0x577E50 (ret 4) */
bool CC_THISCALL S4R_CGameHost_OnSendToEachClient417(game::net::CGameHost *self, const void *arg); /* 0x577950 (ret 4) */
bool CC_THISCALL S4R_CGameHost_OnSendToEachClient3FA(game::net::CGameHost *self, const void *arg); /* 0x57AA90 (ret 4) */
bool CC_THISCALL S4R_CGameHost_OnStartLobbyMsg(game::net::CGameHost *self, const void *arg);    /* 0x579350 (ret 4) */
bool CC_THISCALL S4R_CGameHost_StampPlayerStacks(game::net::CGameHost *self, const int8_t *player); /* 0x579DA0 (ret 4) */
bool CC_THISCALL S4R_CGameHost_OnClientGone(game::net::CGameHost *self, const void *arg);       /* 0x577D50 (ret 4) */
bool CC_THISCALL S4R_CGameHost_OnSendPlayerAddresses(game::net::CGameHost *self, const void *arg); /* 0x577E60 (ret 4) */
bool CC_THISCALL S4R_CGameHost_OnStartHostSearch(game::net::CGameHost *self, uint32_t address);   /* 0x5770A0 (ret 4) */
bool CC_THISCALL S4R_CGameHost_OnSyncReportA(game::net::CGameHost *self, const uint8_t *record);  /* 0x57ACD0 (ret 4) */
bool CC_THISCALL S4R_CGameHost_OnSyncReportB(game::net::CGameHost *self, const uint8_t *record);  /* 0x57AD40 (ret 4) */
bool CC_THISCALL S4R_CGameHost_OnRemoveSlot(game::net::CGameHost *self, uint32_t slot);           /* 0x57B380 (ret 4) */
bool CC_THISCALL S4R_CGameHost_OnEngineEventA(game::net::CGameHost *self, const void *arg);       /* 0x57A710 (ret 4) */
bool CC_THISCALL S4R_CGameHost_OnEngineEventB(game::net::CGameHost *self, const void *arg);       /* 0x57AAB0 (ret 4) */
bool CC_THISCALL S4R_CGameHost_OnShowMessage96A(game::net::CGameHost *self, const void *arg);   /* 0x5778A0 (ret 4) */
bool CC_THISCALL S4R_CGameHost_OnShowMessage96C(game::net::CGameHost *self, const void *arg);   /* 0x577970 (ret 4) */
bool CC_THISCALL S4R_CGameHost_OnShowMessage96E(game::net::CGameHost *self, const void *arg);   /* 0x577A20 (ret 4) */
bool CC_THISCALL S4R_CGameHost_OnShowMessage9BE(game::net::CGameHost *self, const void *arg);   /* 0x57B400 (ret 4) */
void CC_THISCALL S4R_CGameHost_SendToHostAddress(game::net::CGameHost *self, int32_t kind, const void *payload, uint32_t payloadLen,
                                                 const void *extra, uint32_t extraLen, uint32_t sendMode); /* 0x57B250 (ret 0x18) */
uint32_t CC_THISCALL S4R_CGameHost_ResolveNameThroughEngine(game::net::CGameHost *self, msvc6::MsvcString name); /* 0x4CCCF0 (ret 0x10) */
bool CC_THISCALL S4R_CGameHost_OnStacksResetAndSend3F9(game::net::CGameHost *self, const void *arg); /* 0x57A5C0 (ret 4) */
bool CC_THISCALL S4R_CGameHost_OnStacksReset(game::net::CGameHost *self, const void *arg);           /* 0x57A970 (ret 4) */
bool CC_THISCALL S4R_CGameHost_OnReportPlayerClan(game::net::CGameHost *self, const void *arg);     /* 0x579260 (ret 4) */
bool CC_THISCALL S4R_CGameHost_OnEventPacket(game::net::CGameHost *self, const void *arg);          /* 0x57AE70 (ret 4) */
bool CC_THISCALL S4R_CGameHost_OnRecordEvent(game::net::CGameHost *self, const void *arg);          /* 0x57AF90 (ret 4) */
uint32_t CC_THISCALL S4R_CGameHost_ReceivedPayloadLength(game::net::CGameHost *self);                 /* 0x5746B0 (ret 0) */
bool CC_THISCALL S4R_CGameHost_OnSendLocalPlayerIndex(game::net::CGameHost *self, const void *arg);  /* 0x579D60 (ret 4) */
bool CC_THISCALL S4R_CGameHost_OnSetSlotAddress(game::net::CGameHost *self, const void *record);     /* 0x578D10 (ret 4) */
bool CC_THISCALL S4R_CGameHost_OnJoinRecord(game::net::CGameHost *self, const void *mode);          /* 0x57A7A0 (ret 4) */
bool CC_THISCALL S4R_CGameHost_OnJoinRequest(game::net::CGameHost *self, const void *payload);     /* 0x577AD0 (ret 4) */
bool CC_THISCALL S4R_CGameHost_OnNewHostRecord(game::net::CGameHost *self, uint32_t index);       /* 0x577540 (ret 4) */
bool CC_THISCALL S4R_CGameHost_OnChatLine(game::net::CGameHost *self, const void *record);           /* 0x578F10 (ret 4) */
bool CC_THISCALL S4R_CGameHost_OnSendChatText(game::net::CGameHost *self, const wchar_t *text);      /* 0x578D70 (ret 4) */
bool CC_THISCALL S4R_CGameHost_OnSingleEventRecord(game::net::CGameHost *self, const void *record);  /* 0x57ADC0 (ret 4) */
bool CC_THISCALL S4R_CGameHost_OnSendGameSettings(game::net::CGameHost *self, const void *arg);      /* 0x577120 (ret 4) */
bool CC_THISCALL S4R_CGameHost_OnClearListBAndPushState(game::net::CGameHost *self, const void *arg); /* 0x577DB0 (ret 4) */
bool CC_THISCALL S4R_CGameHost_OnPlayerCountRecord(game::net::CGameHost *self, const void *arg);     /* 0x5793B0 (ret 4) */
bool CC_THISCALL S4R_CGameHost_OnSlotChangeRequest(game::net::CGameHost *self, const void *arg);     /* 0x57B870 (ret 4) */
bool CC_THISCALL S4R_CGameHost_OnSwapSlots(game::net::CGameHost *self, const void *arg);            /* 0x57B4B0 (ret 4) */

void CC_CDECL S4R_CGameHost_SendSlotRequest(const game::net::SSlotRequest *request);      /* 0x57D3B0 */
void CC_CDECL S4R_CGameHost_SendSlotValueRequest(const game::net::SSlotRequest *request); /* 0x57D3F0 */
bool CC_THISCALL S4R_CGameHost_OnMapBlockRequest(game::net::CGameHost *self, const void *arg); /* 0x5783F0 (ret 4) */
bool CC_THISCALL S4R_CGameHost_OnMapBlockArrived(game::net::CGameHost *self, const void *record); /* 0x578840 (ret 4) */
bool CC_THISCALL S4R_CGameHost_OnMapCheckRecord(game::net::CGameHost *self, const void *arg);     /* 0x577260 (ret 4) */
bool CC_THISCALL S4R_CGameHost_OnSettingsRecord(game::net::CGameHost *self, const void *arg);     /* 0x578220 (ret 4) */

#endif
