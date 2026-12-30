/**
 * @file CGameHost.cpp
 * @brief The network session: CGameHost, CNetGame, CClientList, CClient and the message stacks
 * @details
 *   Functions at 0x572D80, 0x5732F0, 0x5746C0, 0x579AB0, 0x57A0E0-0x57A2E0, 0x57B360, 0x57BC80, 0x57CA90, 0x57D720,
 *   0x57E410, 0x57E440 and 0x4CA690. CGameHost sits at *(g_pNetGame + 8), with the database report.
 *   Only the per-tick Tick (0x57A2E0) runs in a single player game. The rest (dropping players, async messages, the
 *   database report) is not exercised: it needs a multiplayer game.
 */

/*
 * CGameHost.cpp - the network session of a game: CGameHost (at *(g_pNetGame + 8)), with the database report
 * ("GameHost.cpp" of the original). Not exercised in a test: it needs a multiplayer game.
 */
#include "s4.h"
#include "engine/IEventEngine.hpp"
#include "game/net/CGameHost.hpp"
#include "game/net/CClientList.hpp"
#include "game/net/CMessageStacks.hpp"
#include "game/net/CSimpleNet.hpp"
#include "game/net/NetLog.hpp"
#include "game/states/CStateGame.hpp"
#include "game/states/lobby/CStateLobbyGameSettings.hpp"
#include "game/states/lobby/CStateLobbyConnect.hpp"
#include "game/net/CGameHostRecordTest.hpp"
#include "game/CGameSettings.hpp"
#include "game/CPlayerManager.hpp"
#include "CInputProcessor.hpp"
#include "BBSupportImports.h"
#include "Win32Imports.h"
#include "msvc6_crt.h"
using engine::CEvn_Event;
using engine::CEvn_Logic;
using game::net::CClientList;
using game::net::CGameHost;
using game::net::CMessageStacks;
using msvc6::MsvcString;

/* the players of the running game (CStateGame_Input.cpp: PlayerInfo, 0x30 bytes from 0x7D19B8) */

static_assert(offsetof(CGameHost, clients) == 0x10, "CGameHost layout");
static_assert(offsetof(CGameHost, engine) == 0xC4, "CGameHost layout");
static_assert(offsetof(CGameHost, handlerTable) == 4, "CGameHost layout");
static_assert(offsetof(CGameHost, sendTarget) == 0x0C, "CGameHost layout");
static_assert(offsetof(CGameHost, queueSentinel) == 0x11C, "CGameHost layout");
static_assert(offsetof(CGameHost, queueCount) == 0x120, "CGameHost layout");
static_assert(sizeof(CGameHost::QueueNode) == 0x28, "a queued event node is 0x28 bytes");
static_assert(offsetof(CGameHost, unk44) == 0x44, "CGameHost layout");
static_assert(offsetof(CGameHost, unk48) == 0x48, "CGameHost layout");
static_assert(offsetof(CGameHost, ownedPtr98) == 0x98, "CGameHost layout");
static_assert(offsetof(CGameHost, listBHead) == 0x110, "CGameHost layout");
static_assert(offsetof(CGameHost, listBCount) == 0x114, "CGameHost layout");

/* the network engine's functions through its vtable (INetworkEngine; the slot numbers are the original's) */
#define NET_SEND(eng, addr, id, buf, size) static_cast<game::net::CSimpleNet *>(eng)->SendPacket(addr, id, buf, size, 1, 1)
#define NET_ADDRESS_NAME(eng, addr)        static_cast<game::net::CSimpleNet *>(eng)->StoreAddressAndConvert(addr)
#define NET_FORGET(eng, addr)              static_cast<game::net::CSimpleNet *>(eng)->RemoveMessagesForAddress(addr)
#define NET_IS_LOCAL(eng, addr)            static_cast<game::net::CSimpleNet *>(eng)->IsListedOrCurrent(addr)


int CGameHost::Tick2() { return stacks->Tick2(); } /* 0x57A2D0 */

/* 0x579640 (thiscall, one stack argument: commit; ret 4; returns al). The branches follow the listing:
   - no stacks: false.
   - deliverAsync set: blocked when reserved08 + tick658 is above tick654 (signed); not set: blocked when tick658 + 1 is at
     least tick654 (signed). Blocked: 0x579DE0 (this), tick654 goes up by one, unk40 = 0, false.
   - otherwise, when the sync mask (0x66480C) and tick658 share a bit and deliverAsync is set: a mask of the players comes
     from 0x57E350 (the stacks, tick658 + 1, &mask); when it answers false, 0x579750 (this, mask) runs and the result is false.
   - the stacks must answer 0x57E180 (channel 0) true; else BBSupportDbgReport (the GameHost.cpp line 0xBCA) and an int3 when
     it answers 1; false.
   - with commit: 0x57E110 (stacks), tick658 and tick654 go up by one, unk40 = 0. True.
   */
bool CGameHost::TickReady(bool commit)
{
    if (!stacks)
        return false;
    /* the blocked branch of the listing (0x57966C): the FlushEventQueue (0x579DE0) call, then the counter and the flag */
    auto blocked = [this]() {
        NetLog::Hold(NetLog::HoldReason::kTickNotDue, stacks->tick658, stacks->tick654, 0);
        FlushEventQueue();
        stacks->tick654++;
        unk40 = 0;
        return false;
    };
    if (deliverAsync) {
        if (stacks->reserved08 + stacks->tick658 > stacks->tick654)
            return blocked();
    } else if (stacks->tick658 + 1 >= stacks->tick654) {
        return blocked();
    }
    /* the sync mask (0x66480C, the player bits) against tick658: only with deliverAsync */
    if ((static_cast<unsigned>(::game::net::CMessageStacks::SyncPlayerMask()) & static_cast<uint32_t>(stacks->tick658)) && deliverAsync) {
        uint32_t mask = 0;
        if (!stacks->CheckTick(Tick2() + 1, &mask)) {
            NetLog::Hold(NetLog::HoldReason::kPlayerMissing, stacks->tick658, stacks->tick654, mask);
            WaitForPlayers(mask);
            return false;
        }
    }
    if (!stacks->ChannelEmpty(0)) {
        NetLog::Hold(NetLog::HoldReason::kChannelNotEmpty, stacks->tick658, stacks->tick654, 0);
        if (BBSupportDbgReport(
                1, "Net\\GameHost.cpp", 0xBCA, "Internal Error (N0) occured! Aborting...\nInterner Fehler (N0) aufgetreten. Das Programm wird beendet!") == 1)
            __asm__ volatile("int3");
        return false;
    }
    if (commit) {
        stacks->ShiftChannels();
        stacks->tick658++;
        stacks->tick654++;
        unk40 = 0;
    }
    return true;
}
int CGameHost::Tick() { return stacks->Tick(); }   /* 0x57A2E0 */

/* 0x57B360 (ret 4): without a network engine every address is the local one */
bool CGameHost::IsLocalAddress(unsigned addr)
{
    if (!engine)
        return true;
    return NET_IS_LOCAL(engine, addr);
}

/* 0x57B320 (thiscall, no stack argument; plain ret): the engine's slot 4 with no argument. The original reads the engine
   at +0xC4 and jumps through its vtable, so a missing engine faults there as well. */
uint32_t CGameHost::LocalAddress()
{
    return static_cast<game::net::CSimpleNet *>(engine)->ReturnDword10();
}

/* 0x574680 (thiscall, one stack argument; ret 4): the original pushes 0, then 0x3F4 when the flag is nonzero (else 0x3EF),
   and calls 0x59BAB0 on the object at +0xC with those two arguments. That is S4R_ListDispatch (type, out = 0). */
bool CGameHost::SendMessagePairA(uint32_t flag)
{
    S4R_ListDispatch(sendTarget, flag != 0 ? 0x3F4u : 0x3EFu, 0);
    return true;
}

/* 0x5795E0 (thiscall, one stack argument; ret 4): the same with 0x3F8 when the flag is nonzero (else 0x3F0) */
bool CGameHost::SendMessagePairB(uint32_t flag)
{
    S4R_ListDispatch(sendTarget, flag != 0 ? 0x3F8u : 0x3F0u, 0);
    return true;
}

/* 0x5746C0 (ret 8). bug of the original kept: the allocator byte of the result is the low byte of its own
   address (read from the argument slot) */
MsvcString *CGameHost::AddressText(MsvcString *out, unsigned addr)
{
    const char *text = engine ? NET_ADDRESS_NAME(engine, addr) : "Unknown";
    out->allocator   = (char)(uintptr_t)out;
    out->ptr         = NULL;
    out->len         = 0;
    out->res         = 0;
    out->Assign(text);
    return out;
}

/* 0x57BC80 (ret 4): report the result of the game to the game database (BBGC), then forget the connection */
bool CGameHost::SendGameResult(int value)
{
    if (!game::CGameSettings::Current()->m_dbGameId || !CGameHost::DatabaseConnection())
        return true;
    BBSupportTracePrint(1, "BBGC: Sending game result to database!");
    int  team = game::CGameSettings::Current()->m_dbPlayerId[(signed char)game::CGameSettings::Current()->m_localPlayerIndex];
    char sql[0x400];
    crt_sprintf(sql, "{ ? = CALL proc_add_game_result( %d, %d, %d, %d, '' ) }", game::CGameSettings::Current()->m_dbGameId, team, team, value);
    S4R_Trace(sql); /* bug of the original kept: the statement is the trace's format */
    int  result;
    bool ok = ((bool (CC_STDCALL *)(void *, const char *, int *))VFUNC(CGameHost::DatabaseConnection(), 3))(CGameHost::DatabaseConnection(), sql, &result);
    if (!ok) {
        BBSupportTracePrint(1, "BBGC: Error for proc_add_game_result!");
        return true;
    }
    if (result)
        BBSupportTracePrintF(1, "BBGC: Error for proc_add_game_result, result: %d!", result);
    operator delete(CGameHost::DatabaseConnection());
    CGameHost::DatabaseConnection() = NULL;
    return true;
}

/* 0x57A0E0 (ret 8): a command to the players of the mask. As host it is sent to the other human players
   (packet 0x40F: the event's first 0x20 bytes and its payload) unless a computer player sent it; the local
   player gets it as an event. */
void CGameHost::SendAsyncMessage(CEvn_Logic *ev, uint8_t mask_)
{
    unsigned mask = mask_;
    S4R_Trace("GameHost.cpp: Sending Async Msg to those Players: %x", mask);
    if (deliverAsync) {
        int senderType = game::CPlayerManager::Info(ev->player).type;
        if (senderType != 2 && senderType != 3) {
            for (int p = 1; p <= game::CPlayerManager::NumPlayers(); p++) {
                int type = game::CPlayerManager::Info(p).type;
                if (type == 2 || type == 3 || p == ::game::CPlayerManager::LocalPlayer() || !(mask & (1u << (p - 1))))
                    continue;
                char     buf[0x400];
                unsigned len = ev->logic1c;
                *(uint16_t *)buf = 0x40F;
                __builtin_memcpy(buf + 2, ev, 0x20);
                __builtin_memcpy(buf + 0x22, (const void *)(uintptr_t)ev->logic18, len);
                static_cast<game::net::CSimpleNet *>(engine)->SendPacket(game::CPlayerManager::Info(p).netAddress, 0xC21, buf, (int)(len + 0x22), 1, 1);
                S4R_Trace("GameHost.cpp: Delivering Async Msg to Owner %d!", p);
            }
        }
    }
    if (mask & (1u << (::game::CPlayerManager::LocalPlayer() - 1))) {
        CEvn_Logic local(ev->type, ev->wParam, ev->player);
        local.lParam  = ev->lParam;
        local.logic18 = ev->logic18;
        local.logic1c = ev->logic1c;
        engine::IEventEngine::Current()->SendAMessage(local);
    }
}

/* 0x579AB0 (ret 4): the player at this network address left. The slot becomes a computer player (or a human
   again at AI level 0), the host moves to the first remaining human when it was the host, the database is
   told and the player is removed from the client list, the message stacks and the engine; event 0x39
   with the player's number follows. false when the address is the local one or not in the game. */
bool CGameHost::DropPlayer(unsigned addr)
{
    if (NET_IS_LOCAL(engine, addr))
        return false;
    unsigned count = (unsigned)game::CGameSettings::Current()->m_sessionPlayerCount;
    unsigned i     = 0;
    for (; i < count; i++)
        if ((unsigned)game::CGameSettings::Current()->m_address[i] == addr)
            break;
    if (i >= count)
        return false;
    stacks->ResetPlayer((int)i);
    stacks->SetPlayerFlag((int)i, 1);
    game::CGameSettings::Current()->m_playerType[i]  = (game::CGameSettings::ConfiguredAILevel() != 0) + 2;
    game::CGameSettings::Current()->m_aiSinceTick[i] = Tick2();
    if (game::CGameSettings::Current()->m_address[i] == game::CGameSettings::Current()->m_hostAddress) {
        S4R_Trace("Gamehost.cpp: Host lost -> replaced!");
        unsigned n = (unsigned)game::CGameSettings::Current()->m_sessionPlayerCount;
        for (unsigned j = 0; j < n; j++) {
            if (game::CGameSettings::Current()->m_playerType[j] != 1)
                continue;
            game::CGameSettings::Current()->m_hostAddress = game::CGameSettings::Current()->m_address[j];
            S4R_Trace("GameHost.cpp: Host lost! New Host is %s", static_cast<game::net::CSimpleNet *>(engine)->StoreAddressAndConvert((unsigned)game::CGameSettings::Current()->m_hostAddress));
            if (static_cast<game::net::CSimpleNet *>(engine)->IsListedOrCurrent((unsigned)game::CGameSettings::Current()->m_hostAddress)) {
                isHost = 1;
                b09    = 0;
                S4R_Trace("GameHost.cpp: We are new Host!!!");
            }
            break;
        }
    }
    if (CGameHost::DatabaseConnection()) {
        char sql[0x400];
        crt_sprintf(sql, "{ ? = CALL proc_delgame_player( %d, %d, -1, '' ) }", game::CGameSettings::Current()->m_dbGameId, game::CGameSettings::Current()->m_dbPlayerId[i]);
        int  result;
        if (!((bool (CC_STDCALL *)(void *, const char *, int *))VFUNC(CGameHost::DatabaseConnection(), 3))(CGameHost::DatabaseConnection(), sql, &result))
            BBSupportTracePrintF(1, "BBGC: Error executing of proc_delgame_player!");
        else if (result)
            BBSupportTracePrintF(1, "BBGC: Error occured during proc_delgame_player for host: %d!", result);
    }
    S4R_Trace("GameHost.cpp: Message stack index#%d set to AI in Tick %d!", (int)i, Tick2());
    if (!clients->Remove((unsigned)game::CGameSettings::Current()->m_address[i]))
        S4R_Trace("GameHost.cpp: Player index#%d could not be removed from client list!", (int)i);
    static_cast<game::net::CSimpleNet *>(engine)->RemoveMessagesForAddress((unsigned)game::CGameSettings::Current()->m_address[i]);
    int p = 1;
    for (; p <= game::CPlayerManager::NumPlayers(); p++)
        if (game::CPlayerManager::Info(p).netAddress == addr)
            break;
    S4R_Trace("GameHost.cpp: Dropping player index#%d", p - 1);
    CEvn_Event ev(0x39, (unsigned)p, 0);
    engine::IEventEngine::Current()->SendAMessage(ev);
    return true;
}

bool CC_THISCALL S4R_CGameHost_DropPlayer(CGameHost *self, unsigned addr) { return self->DropPlayer(addr); }
void CC_THISCALL S4R_CGameHost_SendAsyncMessage(CGameHost *self, CEvn_Logic *ev, uint8_t mask) { self->SendAsyncMessage(ev, mask); }
int CC_THISCALL S4R_CGameHost_Tick2(CGameHost *self) { return self->Tick2(); }

/* 0x579640 (hook entry) */
bool CC_THISCALL S4R_CGameHost_TickReady(CGameHost *self, uint8_t commit)
{
    bool r = self->TickReady(commit != 0);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}
int CC_THISCALL S4R_CGameHost_Tick(CGameHost *self) { return self->Tick(); }
bool CC_THISCALL S4R_CGameHost_IsLocalAddress(CGameHost *self, unsigned addr) { return self->IsLocalAddress(addr); }
bool CC_THISCALL S4R_CGameHost_SendGameResult(CGameHost *self, int value) { return self->SendGameResult(value); }
/* the original ends in a jump to the engine's slot 4 (plain ret); here its body is called directly (tools/checkrets.py) */
uint32_t CC_THISCALL S4R_CGameHost_LocalAddress(CGameHost *self)
{
    return self->LocalAddress();
}
bool CC_THISCALL S4R_CGameHost_SendMessagePairA(CGameHost *self, uint32_t flag)
{
    const bool result = self->SendMessagePairA(flag);
    S4R_NO_TAIL_JUMP();
    return result;
}
bool CC_THISCALL S4R_CGameHost_SendMessagePairB(CGameHost *self, uint32_t flag)
{
    const bool result = self->SendMessagePairB(flag);
    S4R_NO_TAIL_JUMP();
    return result;
}
MsvcString *CC_THISCALL S4R_CGameHost_AddressText(CGameHost *self, MsvcString *out, unsigned addr)
{
    return self->AddressText(out, addr);
}

/* 0x57BF60 (thiscall, one stack argument: the delay; ret 4): the message stacks (+0x14) get CMessageStacks::SetTimers (0x57E480)
 * with the count of the game settings (+0x58) and the delay. The result is the one of SetTimers, returned as it is. */
int CGameHost::SetStackTimers(uint32_t delay)
{
    const int players = game::CGameSettings::Current()->m_sessionPlayerCount;
    return stacks->SetTimers(players, delay);
}

int CC_THISCALL S4R_CGameHost_SetStackTimers(CGameHost *self, uint32_t delay)
{
    const int result = self->SetStackTimers(delay);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x57A050 (thiscall, one stack argument: the event; ret 4; the eax of the original is returned). The sender's player type decides:
 * 2 or 3 (a computer player) gives the event to the message stacks (CMessageStacks::AddEvent, 0x57DF40; its eax is returned unchanged).
 * Any other event is appended after the sentinel's last node (the sentinel is at +0x11C, its prev is the last node) and the
 * count goes up; the eax is then (count + 1) with its low byte set to 1, as the original leaves it. */
uint32_t CGameHost::QueueEvent(CEvn_Logic *ev)
{
    const int kind = game::CPlayerManager::Info(ev->player).type;
    if (kind == 2 || kind == 3)
        return stacks->AddEvent(ev);

    QueueNode *const head = queueSentinel;
    QueueNode *const tail = head->prev;
    QueueNode *const node = reinterpret_cast<QueueNode *>(game_new(0x28));
    node->next = head ? head : node;
    node->prev = tail ? tail : node;
    head->prev = node;
    node->prev->next = node;
    /* 0x57C0B0 (cdecl): the whole event is copied into the node, the player byte at +0x1E included; the drain loop (0x579F1A)
       hands node + 8 to the message stacks. The copy's vtable is CEvn_Logic's (the original's CNet_Event, 0x603F70, behaves the same). */
    static_assert(sizeof(CEvn_Logic) == sizeof(node->event), "the queued event is 0x20 bytes");
    ::new (static_cast<void *>(node->event)) CEvn_Logic(*ev);
    const uint32_t count = queueCount + 1u;
    queueCount = count;
    return (count & 0xFFFFFF00u) | 1u;
}

uint32_t CC_THISCALL S4R_CGameHost_QueueEvent(CGameHost *self, CEvn_Logic *ev)
{
    const uint32_t result = self->QueueEvent(ev);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x57B090 (thiscall, no stack argument; ret 0). With deliverAsync set, the send target gets the list dispatch of 0x3FC with 0. Else
 * the engine gets a CEvn_Event of type 0x19 (its constructor reads the current handle, as the original's inline constructor does). */
void CGameHost::SendTickEvent()
{
    if (deliverAsync != 0) {
        S4R_ListDispatch(sendTarget, 0x3FCu, 0);
        return;
    }
    CEvn_Event ev(0x19u, 0u, 0u);
    engine::IEventEngine::Current()->SendAMessage(ev);
}

void CC_THISCALL S4R_CGameHost_SendTickEvent(CGameHost *self)
{
    self->SendTickEvent();
    S4R_NO_TAIL_JUMP();
}

/* 0x579620 - stores the stacks object at +0x14 the first time only: false when it is already set (the name follows the use) */
bool CC_THISCALL S4R_CGameHost_SetStacksOnce(CGameHost *self, CMessageStacks *stacks)
{
    if (self->stacks != NULL)
        return false;
    self->stacks = stacks;
    return true;
}

/* 0x4D3160 (cdecl, no arguments; ret 0): the AI level, the global at 0x7B8DF8 (ConfiguredAILevel()); the value is the eax result */
int CGameHost::AILevel()
{
    return game::CGameSettings::ConfiguredAILevel();
}

int CC_CDECL S4R_CGameHost_AILevel()
{
    const int level = game::net::CGameHost::AILevel();
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return level;
}

/* 0x57A2F0 (thiscall, one stack argument: out; ret 4; returns out). The message stacks are at +0x14 (ecx); their
 * CMessageStacks::FrontOfFirstBusyStack (0x57DFD0) fills out. The original's zero store to a dead slot is not kept. */
engine::CEvn_Logic *CGameHost::NextEvent(CEvn_Logic *out)
{
    stacks->FrontOfFirstBusyStack(out);
    return out;
}

engine::CEvn_Logic *CC_THISCALL S4R_CGameHost_NextEvent(CGameHost *self, CEvn_Logic *out)
{
    CEvn_Logic *const r = self->NextEvent(out);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x57C070 (thiscall, two stack arguments: out, node; ret 8; returns out). The list object is at +0x118: its sentinel is at +0x11C and its
 * count at +0x120 (queueCount). The node is unlinked; the payload at node + 8 gets slot 2 with flag 0 (the thiscall call of the original,
 * one stack argument, ret 4, presumed as the caller does not clean up); the node is deleted; the count goes down; *out = the old next. */
CGameHost::QueueNode **CGameHost::EraseQueueNode(QueueNode **out, QueueNode *node)
{
    QueueNode *const next = node->next;
    node->prev->next      = next;
    next->prev            = node->prev;
    reinterpret_cast<CEvn_Logic *>(node->event)->VectorDeletingDestructor(0);
    game_delete(node);
    queueCount--;
    *out = next;
    return out;
}

game::net::CGameHost::QueueNode **CC_THISCALL S4R_CGameHost_EraseQueueNode(CGameHost *self, CGameHost::QueueNode **out, CGameHost::QueueNode *node)
{
    CGameHost::QueueNode **const r = self->EraseQueueNode(out, node);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x57BFD0 (thiscall, two stack arguments: out, node; ret 8; returns out). The list object is at +0x10C: its sentinel is at +0x110 and its
 * count at +0x114 (listBCount). The node is unlinked and deleted (no payload call); the count goes down; *out = the old next. */
void **CGameHost::EraseListBNode(void **out, void *node)
{
    void **const n    = static_cast<void **>(node);
    void *const  next = n[0];
    void *const  prev = n[1];
    static_cast<void **>(prev)[0] = next;
    static_cast<void **>(next)[1] = prev;
    game_delete(node);
    listBCount--;
    *out = next;
    return out;
}

void **CC_THISCALL S4R_CGameHost_EraseListBNode(CGameHost *self, void **out, void *node)
{
    void **const r = self->EraseListBNode(out, node);
    S4R_NO_TAIL_JUMP();
    return r;
}

static_assert(offsetof(CGameHost::ListBNode, key) == 0x08, "ListBNode layout: the record starts at +8");
static_assert(offsetof(CGameHost::ListBNode, stamp) == 0x0D, "ListBNode layout: the stamp is at record byte 5");
static_assert(sizeof(CGameHost::ListBNode) == 0x171, "ListBNode layout: 8 bytes of links and the 0x169-byte record");

/* 0x5773C0 (thiscall, one stack argument: the record; ret 4; returns al = 1). The record's test 0x57BD70 (thiscall, one argument, ret 4,
 * not rebuilt) comes first. The sentinel is at +0x110 and the count at +0x114. A node whose key (the record's first dword) is already in
 * the list is replaced in place: the new node takes its position and the old node is deleted, so the count does not change. Otherwise the
 * record is appended at the end and the count goes up. Both paths then call 0x57D0E0 (no arguments, ret 0, not rebuilt). The record is
 * copied byte for byte (0x169 bytes, at node + 8). */
bool CGameHost::QueueListB(const uint8_t *record)
{
    const uint32_t kRecordSize = 0x169;

    if (!S4R_CGameHost_RecordTest(this, record))
        return true;

    ListBNode *const sentinel = static_cast<ListBNode *>(listBHead);
    const uint32_t key = *reinterpret_cast<const uint32_t *>(record);

    ListBNode *found = NULL;
    for (ListBNode *node = sentinel->next; node != sentinel; node = node->next) {
        if (node->key == key) {
            found = node;
            break;
        }
    }

    if (found == NULL) {
        ListBNode *const last = sentinel->prev;
        ListBNode *const node = static_cast<ListBNode *>(game_new(0x174));
        node->next = sentinel;
        node->prev = last;
        sentinel->prev = node;
        last->next = node;
        for (uint32_t i = 0; i < kRecordSize; i++)
            reinterpret_cast<uint8_t *>(&node->key)[i] = record[i];
        listBCount++;
    } else {
        ListBNode *const old = found;
        ListBNode *const before = old->prev;
        ListBNode *const after = old->next;
        ListBNode *const node = static_cast<ListBNode *>(game_new(0x174));
        node->prev = before;
        before->next = node;
        node->next = after;
        after->prev = node;
        for (uint32_t i = 0; i < kRecordSize; i++)
            reinterpret_cast<uint8_t *>(&node->key)[i] = record[i];
        game_delete(old);
    }

    S4R_CStateLobbyConnect_RebuildSessionList();
    return true;
}

bool CC_THISCALL S4R_CGameHost_QueueListB(CGameHost *self, const uint8_t *record)
{
    const bool r = self->QueueListB(record);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x5774C0 (thiscall, no argument; plain ret). The sweep runs over the second list from its first node. A node whose stamp + 6000 is
 * before timeGetTime() (the stamp is the record's bytes 5..8) is unlinked and deleted, the count goes down, and the sweep continues at
 * the second node of the list (the original reads the sentinel's next and then its next; kept). When a node was deleted, 0x57D0E0 is
 * called. */
void CGameHost::ExpireListB()
{
    const uint32_t kLifetimeMs = 6000;

    ListBNode *const sentinel = static_cast<ListBNode *>(listBHead);
    const uint32_t now = winapi::winmm::timeGetTime();
    bool changed = false;

    ListBNode *node = sentinel->next;
    while (node != sentinel) {
        if (static_cast<uint32_t>(node->stamp + kLifetimeMs) < now) {
            ListBNode *const prev = node->prev;
            ListBNode *const next = node->next;
            prev->next = next;
            next->prev = prev;
            game_delete(node);
            listBCount--;
            changed = true;
            /* bug of the original kept: after a deletion the sweep resumes at the second node, so the new first node is not tested */
            node = sentinel->next->next;
        } else {
            node = node->next;
        }
    }

    if (changed)
        S4R_CStateLobbyConnect_RebuildSessionList();
}

void CC_THISCALL S4R_CGameHost_ExpireListB(CGameHost *self)
{
    self->ExpireListB();
    S4R_NO_TAIL_JUMP();
}

/* the operator delete of the original (cdecl, one argument) */
#define OPERATOR_DELETE(block) msvc6::OperatorDelete((block))

/* 0x574510 (thiscall, no argument; ret 0): the body of the destructor. Its C++ exception frame (cleanup only, no catch) is not
 * reproduced. The order is the original's: the vtable (CGameHost); the message stacks and the client list (their slot 0 with flag 1,
 * then the pointer is cleared); the send target (its list cleared through S4R_ListClear, then deleted); +0x48 and +0x44 (deleted); the
 * engine (its slot 0, with no argument); the eight pointers at +0x98 (deleted); the queue at +0x118 (every node erased through 0x57C070,
 * the list object at +0x118, then the sentinel is deleted); the second list at +0x10C (every node erased through 0x57BFD0, then its head
 * is deleted); last the base's part: the handler table (+4) is deleted and the vtable becomes 0x5D7608. */
CGameHost::~CGameHost()
{
    if (stacks) {
        stacks->CallScalarDeleting(1);
        stacks = NULL;
    }
    if (clients) {
        delete clients;
        clients = NULL;
    }
    if (sendTarget) {
        S4R_ListClear(sendTarget);
        OPERATOR_DELETE(sendTarget);
        sendTarget = NULL;
    }
    if (unk48) {
        OPERATOR_DELETE(unk48);
        unk48 = NULL;
    }
    if (unk44) {
        OPERATOR_DELETE(unk44);
        unk44 = NULL;
    }
    if (engine) {
        static_cast<game::net::CSimpleNet *>(engine)->Delete();
        engine = NULL;
    }
    for (int k = 0; k < 8; ++k) {
        if (ownedPtr98[k]) {
            OPERATOR_DELETE(ownedPtr98[k]);
            ownedPtr98[k] = NULL;
        }
    }
    /* the queue: the list object is at +0x118; every node is erased by 0x57C070 (hidden iterator result, then the node) */
    QueueNode *const sentinel = queueSentinel;
    QueueNode *node           = sentinel->next;
    while (node != sentinel) {
        QueueNode *const victim = node;
        node                    = node->next;
        QueueNode        *iter  = NULL;
        EraseQueueNode(&iter, victim);
    }
    OPERATOR_DELETE(queueSentinel);
    queueSentinel = NULL;
    queueCount    = 0;
    /* the second list: the object is at +0x10C; every node is erased by 0x57BFD0 (the same argument order) */
    void *const sentinelB = listBHead;
    void        *nodeB    = *static_cast<void **>(sentinelB);
    while (nodeB != sentinelB) {
        void *const victimB = nodeB;
        nodeB               = *static_cast<void **>(victimB);
        void       *iterB   = NULL;
        EraseListBNode(&iterB, victimB);
    }
    OPERATOR_DELETE(listBHead);
    listBHead  = NULL;
    listBCount = 0;
}

/* the hook entry of 0x574510 (thiscall, ret 0) */
void CC_THISCALL S4R_CGameHost_DestructBody(CGameHost *self)
{
    self->CGameHost::~CGameHost();
    S4R_NO_TAIL_JUMP();
}

/* 0x574290 (vtable slot 1): the (offset, handler) pairs stored into the table at this+4, in the original's order */
struct HandlerEntry {
    uint32_t    offset;
    const void *handler;
};
static const HandlerEntry kHandlerTableEntries[] = {
    {0x88, reinterpret_cast<const void *>(&S4R_CGameHost_OnRejectIgnored)},
    {0x04, reinterpret_cast<const void *>(&S4R_CGameHost_OnSetHostFlag)},
    {0x08, reinterpret_cast<const void *>(&S4R_CGameHost_OnReadyFlagA)},
    {0x0C, reinterpret_cast<const void *>(&S4R_CGameHost_OnAcceptIgnoredB)},
    {0x10, reinterpret_cast<const void *>(&S4R_CGameHost_OnStartHostSearch)},
    {0x40, reinterpret_cast<const void *>(&S4R_CGameHost_OnJoinRecordFromClient)},
    {0x48, reinterpret_cast<const void *>(&S4R_CGameHost_OnStacksResetAndSend3F9)},
    {0x4C, reinterpret_cast<const void *>(&S4R_CGameHost_OnEngineEventA)},
    {0x5C, reinterpret_cast<const void *>(&S4R_CGameHost_OnJoinRecord)},
    {0x60, reinterpret_cast<const void *>(&S4R_CGameHost_OnAcceptIgnoredC)},
    {0x68, reinterpret_cast<const void *>(&S4R_CGameHost_OnStacksReset)},
    {0x70, reinterpret_cast<const void *>(&S4R_CGameHost_OnSendToEachClient3FA)},
    {0x74, reinterpret_cast<const void *>(&S4R_CGameHost_OnEngineEventB)},
    {0x7C, reinterpret_cast<const void *>(&S4R_CGameHost_OnGameInitFinished)},
    {0x80, reinterpret_cast<const void *>(&S4R_CGameHost_OnSyncReportA)},
    {0x84, reinterpret_cast<const void *>(&S4R_CGameHost_OnSingleEventRecord)},
    {0x00, reinterpret_cast<const void *>(&S4R_CGameHost_OnAcceptIgnoredD)},
    {0x90, reinterpret_cast<const void *>(&S4R_CGameHost_OnAcceptIgnored)},
    {0x8C, reinterpret_cast<const void *>(&S4R_CGameHost_OnSendGameSettings)},
    {0x98, reinterpret_cast<const void *>(&S4R_CGameHost_OnMapCheckRecord)},
    {0xA0, reinterpret_cast<const void *>(&S4R_CGameHost_OnNewHostRecord)},
    {0x9C, reinterpret_cast<const void *>(&S4R_CGameHost_OnJoinRequest)},
    {0xA8, reinterpret_cast<const void *>(&S4R_CGameHost_OnSettingsRecord)},
    {0xAC, reinterpret_cast<const void *>(&S4R_CGameHost_OnSetSlotAddress)},
    {0xA4, reinterpret_cast<const void *>(&S4R_CGameHost_OnClearListBAndPushState)},
    {0x18, reinterpret_cast<const void *>(&S4R_CGameHost_OnRefreshSlots)},
    {0xB0, reinterpret_cast<const void *>(&S4R_CGameHost_OnSendPlayerAddresses)},
    {0x1C, reinterpret_cast<const void *>(&S4R_CGameHost_OnPlayerCountRecord)},
    {0x20, reinterpret_cast<const void *>(&S4R_CGameHost_OnReportPlayerClan)},
    {0x24, reinterpret_cast<const void *>(&S4R_CGameHost_OnStartLobbyMsg)},
    {0xB4, reinterpret_cast<const void *>(&S4R_CGameHost_OnChatLine)},
    {0xB8, reinterpret_cast<const void *>(&S4R_CGameHost_OnShowMessage96A)},
    {0xBC, reinterpret_cast<const void *>(&S4R_CGameHost_OnRecordEvent)},
    {0xC0, reinterpret_cast<const void *>(&S4R_CGameHost_OnSendLocalPlayerIndex)},
    {0xC4, reinterpret_cast<const void *>(&S4R_CGameHost_StampPlayerStacks)},
    {0xC8, reinterpret_cast<const void *>(&S4R_CGameHost_OnHostAnnounce)},
    {0xCC, reinterpret_cast<const void *>(&S4R_CGameHost_OnReadyFlagB)},
    {0xD0, reinterpret_cast<const void *>(&S4R_CGameHost_OnMapBlockRequest)},
    {0xD4, reinterpret_cast<const void *>(&S4R_CGameHost_OnMapBlockArrived)},
    {0xE0, reinterpret_cast<const void *>(&S4R_CGameHost_OnClientGone)},
    {0xE4, reinterpret_cast<const void *>(&S4R_CGameHost_OnShowMessage96C)},
    {0xE8, reinterpret_cast<const void *>(&S4R_CGameHost_OnShowMessage96E)},
    {0xEC, reinterpret_cast<const void *>(&S4R_CGameHost_OnSendToEachClient417)},
    {0xF4, reinterpret_cast<const void *>(&S4R_CGameHost_OnSendChatText)},
    {0xF0, reinterpret_cast<const void *>(&S4R_CGameHost_OnSeatPlayers)},
    {0xF8, reinterpret_cast<const void *>(&S4R_CGameHost_OnSlotChangeRequest)},
    {0xFC, reinterpret_cast<const void *>(&S4R_CGameHost_OnRemoveSlot)},
    {0x100, reinterpret_cast<const void *>(&S4R_CGameHost_OnShowMessage9BE)},
    {0x104, reinterpret_cast<const void *>(&S4R_CGameHost_OnEventPacket)},
    {0x108, reinterpret_cast<const void *>(&S4R_CGameHost_OnSyncReportB)},
    {0x10C, reinterpret_cast<const void *>(&S4R_CGameHost_OnSwapSlots)},
};

/* 0x574290 (vtable slot 1; thiscall, no stack argument; plain ret; eax = the table pointer). The table pointer is read
   again for every store, as the original does. The name is a guess. */
void *CGameHost::InstallHandlerTable()
{
    const unsigned count = sizeof(kHandlerTableEntries) / sizeof(kHandlerTableEntries[0]);
    for (unsigned i = 0; i < count; ++i) {
        uint8_t *const table = handlerTable;
        *reinterpret_cast<const void **>(table + kHandlerTableEntries[i].offset) = kHandlerTableEntries[i].handler;
    }
    return handlerTable;
}

CGameHost *CC_THISCALL S4R_CGameHost_DeletingDestructor(CGameHost *self, uint8_t flags)
{
    self->CGameHost::~CGameHost();
    if (flags & 1)
        OPERATOR_DELETE(self);
    S4R_NO_TAIL_JUMP();
    return self;
}

void *CC_THISCALL S4R_CGameHost_InstallHandlerTable(CGameHost *self)
{
    void *const result = self->InstallHandlerTable();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* Message handlers of the handler table (see CGameHost.hpp for the names, which are guesses). */

/* 0x574500: al = 1 */
bool CGameHost::OnAcceptIgnored(const void *) { return true; }

/* 0x575430: al = 1 */
bool CGameHost::OnAcceptIgnoredB(const void *) { return true; }

/* 0x575440: isHost = 1, al = 1 */
bool CGameHost::OnSetHostFlag(const void *)
{
    isHost = 1;
    return true;
}

/* 0x577040: isHost = 1, then 0x3F1 to the send target (with 0) */
bool CGameHost::OnHostAnnounce(const void *)
{
    isHost = 1;
    S4R_ListForward(sendTarget, 0x3F1u, 0u);
    return true;
}

/* 0x577060: b09 = 1, then 0x3F2 to the send target (with 0) */
bool CGameHost::OnReadyFlagA(const void *)
{
    b09 = 1;
    S4R_ListForward(sendTarget, 0x3F2u, 0u);
    return true;
}

/* 0x577080: the same body as 0x577060 */
bool CGameHost::OnReadyFlagB(const void *)
{
    b09 = 1;
    S4R_ListForward(sendTarget, 0x3F2u, 0u);
    return true;
}

/* 0x579610: al = 0 */
bool CGameHost::OnRejectIgnored(const void *) { return false; }

/* 0x57A960: al = 1 */
bool CGameHost::OnAcceptIgnoredC(const void *) { return true; }

/* 0x57B080: al = 1 */
bool CGameHost::OnAcceptIgnoredD(const void *) { return true; }

/* 0x577E50: SendLobbyPlayerRecords with flag 0; al = 1 */
bool CGameHost::OnRefreshSlots(const void *)
{
    SendLobbyPlayerRecords(0u);
    return true;
}

/* 0x577950: SendToHostAddress (0x57B250) with kind 0x417, no payload, no extra and sendMode 1; al = 1 */
bool CGameHost::OnSendToEachClient417(const void *)
{
    SendToHostAddress(0x417, NULL, 0u, NULL, 0u, 1u);
    return true;
}

/* 0x57AA90: the same as 0x577950 with kind 0x3FA */
bool CGameHost::OnSendToEachClient3FA(const void *)
{
    SendToHostAddress(0x3FA, NULL, 0u, NULL, 0u, 1u);
    return true;
}

/* 0x579350: with deliverAsync, 0x577ED0 (original) with flag 1, then the clients are erased from the front while the
   list holds a whole client (the original's test: first is not null and (last - first) has bits above 0x1F). Then 0x3F4
   (deliverAsync) or 0x3F5 goes to the send target (with 0); al = 1 */
bool CGameHost::OnStartLobbyMsg(const void *)
{
    if (deliverAsync) {
        SendLobbyPlayerRecords(1u);
        while (clients->first != NULL &&
               ((reinterpret_cast<uintptr_t>(clients->last) - reinterpret_cast<uintptr_t>(clients->first)) & ~uintptr_t(0x1F)) != 0)
            clients->EraseAt(0);
        S4R_ListForward(sendTarget, 0x3F4u, 0u);
    } else {
        S4R_ListForward(sendTarget, 0x3F5u, 0u);
    }
    return true;
}

/* 0x579DA0: the stamp of channels 1 .. channels-1 for the player byte at the argument gets timeGetTime(); al = 1 */
bool CGameHost::StampPlayerStacks(const int8_t *player)
{
    const uint32_t now = winapi::winmm::timeGetTime();
    const int      p   = *player;
    for (int channel = 1; channel < stacks->channels; ++channel)
        (*stacks->At(channel, p))->stamp18 = now;
    return true;
}

bool CC_THISCALL S4R_CGameHost_OnAcceptIgnored(CGameHost *self, const void *arg)
{
    const bool result = self->OnAcceptIgnored(arg);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_CGameHost_OnAcceptIgnoredB(CGameHost *self, const void *arg)
{
    const bool result = self->OnAcceptIgnoredB(arg);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_CGameHost_OnSetHostFlag(CGameHost *self, const void *arg)
{
    const bool result = self->OnSetHostFlag(arg);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_CGameHost_OnHostAnnounce(CGameHost *self, const void *arg)
{
    const bool result = self->OnHostAnnounce(arg);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_CGameHost_OnReadyFlagA(CGameHost *self, const void *arg)
{
    const bool result = self->OnReadyFlagA(arg);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_CGameHost_OnReadyFlagB(CGameHost *self, const void *arg)
{
    const bool result = self->OnReadyFlagB(arg);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_CGameHost_OnRejectIgnored(CGameHost *self, const void *arg)
{
    const bool result = self->OnRejectIgnored(arg);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_CGameHost_OnAcceptIgnoredC(CGameHost *self, const void *arg)
{
    const bool result = self->OnAcceptIgnoredC(arg);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_CGameHost_OnAcceptIgnoredD(CGameHost *self, const void *arg)
{
    const bool result = self->OnAcceptIgnoredD(arg);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_CGameHost_OnRefreshSlots(CGameHost *self, const void *arg)
{
    const bool result = self->OnRefreshSlots(arg);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_CGameHost_OnSendToEachClient417(CGameHost *self, const void *arg)
{
    const bool result = self->OnSendToEachClient417(arg);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_CGameHost_OnSendToEachClient3FA(CGameHost *self, const void *arg)
{
    const bool result = self->OnSendToEachClient3FA(arg);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_CGameHost_OnStartLobbyMsg(CGameHost *self, const void *arg)
{
    const bool result = self->OnStartLobbyMsg(arg);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_CGameHost_StampPlayerStacks(CGameHost *self, const int8_t *player)
{
    const bool result = self->StampPlayerStacks(player);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x577D50 (thiscall, one stack argument (not read); ret 4; al = 1): the client that the engine's slot 9 names leaves the session */
bool CGameHost::OnClientGone(const void *)
{
    game::net::CSimpleNet *const net = static_cast<game::net::CSimpleNet *>(engine);
    const unsigned address = net->ReturnDword17C();
    S4R_CGameSettings_ClaimSlot(static_cast<int32_t>(address), -1);
    net->RemoveMessagesForAddress(address);
    if (!clients->Remove(address)) {
        const char *const name = net->StoreAddressAndConvert(address);
        S4R_Trace("GameHost.cpp: Unable to removed client ip %s!", name);
    }
    S4R_CStateLobbyGameSettings_RedrawStep();
    return true;
}

bool CC_THISCALL S4R_CGameHost_OnClientGone(CGameHost *self, const void *arg)
{
    const bool result = self->OnClientGone(arg);
    S4R_NO_TAIL_JUMP();
    return result;
}
