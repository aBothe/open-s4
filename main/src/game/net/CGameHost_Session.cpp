/**
 * @file CGameHost_Session.cpp
 * @brief CGameHost: constructor, lobby poll, event queue flush, waiting for players
 * @details
 *   CGameHost (CGameHost.hpp): 0x573B00, 0x574970, 0x579750 and 0x579DE0. Their C++ exception frames (cleanup of
 *   temporaries only) are not reproduced. Not exercised in a test: they need a multiplayer game.
 */
#include "s4.h"
#include "game/net/SWinsockLibrary.hpp"
#include "msvc6_string.h"
#include "engine/IEventEngine.hpp"
#include "game/net/CGameHost.hpp"
#include "game/net/CNetGame.hpp"
#include "game/net/CNet_Event.hpp"
#include "game/net/CClientList.hpp"
#include "game/net/CMessageStacks.hpp"
#include "game/net/CSimpleNet.hpp"
#include "game/CGameSettings.hpp"

/* 0x575100 (thiscall, no arguments; plain ret): the receive step of the poll, which pops the engine's messages and handles
 * each one (S4R_CGameHost_ReceiveMessages, CGameHost_Receive.cpp) */
#define ReceiveMessagesStep ((void (CC_THISCALL *)(void *))0x00575100)
/* 0x57EA30 (thiscall on the block, no arguments; returns the block; not rebuilt): the network engine's constructor */
#define NetEngineConstruct ((void *(CC_THISCALL *)(void *))0x0057EA30)
#include "game/CPlayerManager.hpp"
#include "game/StateList.hpp"
#include "game/CTextMsgHandler.hpp"
#include "CInputProcessor.hpp"
#include "game/states/CStateGame.hpp"
#include "msvc6_string.h"
#include "game/CGameStateHandler.hpp"
#include "game/states/lobby/CStateLobbyGameSettings.hpp"
#include "game/states/CStateMessageBox.hpp"
#include "game/states/CStateMainMenu.hpp"
#include "BBSupportImports.h"
#include "Win32Imports.h"
#include "msvc6_crt.h"
#include "msvc6_msvcp.h"
using engine::CEvn_Event;
using engine::CEvn_Logic;
using game::net::CClientList;
using game::net::CGameHost;
using msvc6::MsvcString;
using msvc6::MsvcWString;

namespace {

/* the timeouts of the host, in milliseconds, and the ratio threshold of the sync test. Names are by use (the readers are the
 * functions named in their comments; no string or RTTI names them): */
/* login: the give-up count is this value / 1000 retries of one second (0xA31BD0) */
inline int32_t &LoginTimeoutMs() { return GAME_VAR(int32_t, 0x00A31BD0); }
/* the wait after a lobby request (Poll, state 0x28), also the wait before the game starts (states 0x1E and 0x12) (0xA31BC0) */
inline uint32_t &RequestTimeoutMs() { return GAME_VAR(uint32_t, 0x00A31BC0); }
/* the wait in state 0x1B before the start is dispatched (0xA31B20) */
inline uint32_t &StartTickTimeoutMs() { return GAME_VAR(uint32_t, 0x00A31B20); }
/* the wait in state 0xF before the missing lobby is dispatched (0xA31B10) */
inline uint32_t &LobbyMissingTimeoutMs() { return GAME_VAR(uint32_t, 0x00A31B10); }
/* the interval of StartGameStep, and the silence of a client before it is removed in CheckLobbyTimeouts (0xA31BB0) */
inline uint32_t &ClientIntervalMs() { return GAME_VAR(uint32_t, 0x00A31BB0); }
/* the time a missing player is kept before he is dropped in WaitForPlayers (0xA31B60) */
inline uint32_t &KickTimeoutMs() { return GAME_VAR(uint32_t, 0x00A31B60); }
/* the time before "Waiting for Player" is shown in WaitForPlayers (0xA31BA0) */
inline uint32_t &WaitNoticeTimeoutMs() { return GAME_VAR(uint32_t, 0x00A31BA0); }
/* the time between two "Waiting for Player" messages (0xA31B40) */
inline uint32_t &WaitNoticeRepeatMs() { return GAME_VAR(uint32_t, 0x00A31B40); }
/* the ratio of JudgeRatio's first test: 3.0 (the fcoms constant of the listing, 0x603F7C) */
inline float &RatioThreshold() { return GAME_VAR(float, 0x00603F7C); }

uint32_t Now() { return winapi::winmm::timeGetTime(); }

/* the first word of the event engine's current target handle, 0 without one (the engine itself is not checked) */
uint32_t CurrentTarget()
{
    void **const handle = engine::IEventEngine::Current()->CurrentHandle();
    return handle ? static_cast<uint32_t>(reinterpret_cast<uintptr_t>(*handle)) : 0u;
}

/* one handler of the send target's list: the four arguments of 0x59BA60, in its order */
struct SHandlerEntry {
    uint8_t  tag;
    uint8_t  payload;
    uint16_t key;
    uint8_t  index;
};

const SHandlerEntry kSendHandlers[] = {
    {0x22, 1, 0x3EF, 0x01}, {0x36, 1, 0x3EF, 0x01}, {0x01, 1, 0x41B, 0x3C},
    {0x01, 1, 0x3E8, 0x24}, {0x01, 3, 0x3F1, 0x03}, {0x03, 3, 0x3E8, 0x23},
    {0x03, 3, 0x3E9, 0x24}, {0x03, 3, 0x3FF, 0x27}, {0x03, 3, 0x403, 0x06},
    {0x03, 3, 0x40B, 0x2C}, {0x03, 3, 0x40C, 0x2D}, {0x03, 3, 0x41A, 0x3D},
    {0x03, 3, 0x417, 0x38}, {0x03, 3, 0x41C, 0x3E}, {0x03, 3, 0x41D, 0x3F},
    {0x03, 3, 0x420, 0x43}, {0x03, 3, 0x412, 0x34}, {0x03, 3, 0x405, 0x08},
    {0x03, 0xF, 0x406, 0x09}, {0x0F, 0xF, 0x3F4, 0x24}, {0x22, 2, 0x3F0, 0x02},
    {0x36, 2, 0x3F0, 0x02}, {0x02, 0x37, 0x3F2, 0x24}, {0x37, 4, 0x416, 0x04},
    {0x37, 0x28, 0x400, 0x28}, {0x04, 4, 0x3FE, 0x26}, {0x04, 4, 0x416, 0x04},
    {0x04, 0x28, 0x400, 0x28}, {0x28, 5, 0x401, 0x29}, {0x28, 0x28, 0x3FE, 0x24},
    {0x28, 4, 0x40E, 0x2E}, {0x28, 4, 0x418, 0x39}, {0x05, 5, 0x402, 0x2A},
    {0x05, 5, 0x40A, 0x2B}, {0x05, 5, 0x40C, 0x2D}, {0x05, 5, 0x419, 0x3B},
    {0x05, 5, 0x41A, 0x3D}, {0x05, 5, 0x41D, 0x40}, {0x05, 5, 0x413, 0x35},
    {0x05, 0x14, 0x408, 0x07}, {0x14, 0x14, 0x408, 0x07}, {0x22, 0xE, 0x3F4, 0x32},
    {0x0E, 0xF, 0x3F1, 0x10}, {0x0F, 0xF, 0x3F5, 0x10}, {0x0F, 0x12, 0x3F6, 0x12},
    {0x12, 0x1E, 0x3FC, 0x1F}, {0x12, 0x12, 0x3FA, 0x1F}, {0x1E, 0x1E, 0x3FA, 0x1F},
    {0x1E, 0x1E, 0x40F, 0x2F}, {0x1E, 0x11, 0x3F7, 0x13}, {0x22, 0x14, 0x3F8, 0x33},
    {0x14, 0xA, 0x407, 0x17}, {0x14, 0xA, 0x3F2, 0x17}, {0x0A, 0xA, 0x418, 0x3A},
    {0x0A, 0xA, 0x415, 0x17}, {0x0A, 0xB, 0x409, 0x18}, {0x0B, 0x19, 0x3F9, 0x1A},
    {0x19, 0x1B, 0x3FC, 0x1C}, {0x1B, 0x11, 0x3FB, 0x1D}, {0x1B, 0x11, 0x410, 0x1D},
    {0x1B, 0x1B, 0x40F, 0x2F}, {0x11, 0x11, 0x3FD, 0x21}, {0x11, 0x11, 0x3ED, 0x20},
    {0x11, 0x11, 0x41F, 0x42}, {0x11, 0x11, 0x40F, 0x2F}, {0x11, 0x11, 0x410, 0x30},
    {0x11, 0x11, 0x411, 0x31}, {0x11, 0x11, 0x41E, 0x41},
};
static_assert(sizeof(kSendHandlers) / sizeof(kSendHandlers[0]) == 68, "68 inserts in the listing");

// Origin (inferred): compiler-generated from ordinary C++: fild/fidiv and fcom with fnstsw in CGameHost::Poll (0x574970)
// Float to int: none
/* the ratio test of Poll in x87, as the original: 0 when sum / samples < 3.0, else 1 when the ratio is at most `limit`,
 * else 2 */
int JudgeRatio(const int32_t *sum, int32_t samples, int32_t limit)
{
    int32_t result;
    __asm__ volatile("fildl  %[sum]\n\t"
                     "fidivl %[samples]\n\t"
                     "fcoms  %[three]\n\t"
                     "fnstsw %%ax\n\t"
                     "testb  $1, %%ah\n\t"
                     "je     1f\n\t"
                     "fstp   %%st(0)\n\t"
                     "movl   $0, %[result]\n\t"
                     "jmp    3f\n"
                     "1:\n\t"
                     "fildl  %[limit]\n\t"
                     "fxch   %%st(1)\n\t"
                     "fcompp\n\t"
                     "fnstsw %%ax\n\t"
                     "movl   $2, %[result]\n\t"
                     "testb  $0x41, %%ah\n\t"
                     "je     3f\n\t"
                     "movl   $1, %[result]\n"
                     "3:\n\t"
                     : [result] "=m"(result)
                     : [sum] "m"(*sum), [samples] "m"(samples), [limit] "m"(limit), [three] "m"(RatioThreshold())
                     : "eax", "st", "st(1)", "memory", "cc");
    return result;
}

} // namespace

/* 0x573B00 (thiscall, one stack argument; ret 4; returns this). The vtable of the base first, the handler table (0x7D0 bytes), the
 * fields, the two list heads (nodes of 0x174 and 0x28 bytes that point to themselves; the list objects' allocator bytes get the
 * argument), the class's vtable, the arrays and the packet (to +0x4EE; +0x4EF is not zeroed), InstallHandlerTable, the send
 * target (0x59B810 and 68 times 0x59BA60), the global 0xA31BF8, the client list (0x572E20), and with deliverAsync the network
 * engine (0x57E9C0; its slot 1 answers true on an error, then slot 2 gives the text).
 * bug of the original kept: lobbyRequestStamp (+0x38) is not set, Poll reads it as a time. */
CGameHost *CGameHost::Construct(bool async)
{
    vptr         = reinterpret_cast<const void *>(static_cast<uintptr_t>(0x005D7608u));
    handlerTable = game_new(0x7D0);
    deliverAsync = async;
    isHost       = 0;
    b09          = 0;
    sendTarget   = NULL;
    clients      = NULL;
    stacks       = NULL;
    unk24 = loginStamp = loginRetries = startTickStamp = lobbyMissingStamp = 0;
    unk3C        = 0;
    unk40        = 0;
    unk44        = NULL;
    unk48        = NULL;
    unk4C        = 0;
    unk4D        = 0;
    unk50        = 0;
    unkB8        = 0;
    unkBC        = 0;
    waitStamp    = 0;
    engine       = NULL;

    listBAlloc[0] = static_cast<char>(async);
    void **const headB = static_cast<void **>(game_new(0x174));
    headB[0]   = headB;
    headB[1]   = headB;
    listBHead  = headB;
    listBCount = 0;
    pad118[0]  = static_cast<char>(async);
    QueueNode *const sentinel = static_cast<QueueNode *>(game_new(0x28));
    sentinel->next = sentinel;
    sentinel->prev = sentinel;
    queueSentinel  = sentinel;
    queueCount     = 0;

    vptr = reinterpret_cast<const void *>(static_cast<uintptr_t>(0x00603F64u));
    __builtin_memset(unk58, 0, sizeof(unk58));
    __builtin_memset(unk78, 0, sizeof(unk78));
    __builtin_memset(ownedPtr98, 0, sizeof(ownedPtr98));
    __builtin_memset(syncSum, 0, sizeof(syncSum));
    __builtin_memset(syncSamples, 0, sizeof(syncSamples));
    __builtin_memset(&packet, 0, 0x4EF - 0x124);
    InstallHandlerTable();

    void *const list = game_new(0x1C);
    sendTarget = list ? static_cast<void *>(S4R_ListConstruct(list, reinterpret_cast<uint8_t *>(this), 0x44, 0x22)) : NULL;
    for (const SHandlerEntry &e : kSendHandlers)
        S4R_ListInsert(sendTarget, e.tag, e.payload, e.key, e.index);

    Current() = this;
    notReadyStamp = 0;
    void *const block = game_new(0x14);
    clients = block ? reinterpret_cast<CClientList *>(block)->Construct() : NULL;

    if (deliverAsync) {
        engine = CreateEngine();
        if (!engine) {
            BBSupportTracePrint(3, reinterpret_cast<const char *>(0x00661A34));
            refusesStart = 1;
            return this;
        }
        if (static_cast<game::net::CSimpleNet *>(engine)->CallReturnByteCC()) {
            MsvcString text;
            MsvcString *const r = static_cast<game::net::CSimpleNet *>(engine)->CallCopyBufferTo(&text);
            BBSupportTracePrintF(3, reinterpret_cast<const char *>(0x00661A20),
                                 r->ptr ? r->ptr : msvc6::StringOps<char>::Nullstr());
            text.Free();
            refusesStart = 1;
            return this;
        }
    }
    refusesStart = 0;
    return this;
}

/* 0x574970 (thiscall, no argument; plain ret; returns al). Without a send target, or when neither host nor b09: true. Else 0x575100;
 * a network engine that is not ready (slot 5 false) has its text traced. As host each remote player with more than 0x14 samples
 * is judged: a ratio below 3.0 boosts him (event 0xFA7 with -35), a ratio above channels / 2 + 1 restrains him (+35); the event
 * goes in the packet 0x40F to him, and his counters are cleared. Then the timeouts by the send target's state, and 0x579490
 * (with b09) or 0x574F20. Returns false. */
bool CGameHost::Poll()
{
    if (!sendTarget)
        return true;
    if (!isHost && !b09)
        return true;
    ReceiveMessagesStep(this);
    if (!static_cast<game::net::CSimpleNet *>(engine)->CallPollNodes()) {
        MsvcString text;
        MsvcString *const r = static_cast<game::net::CSimpleNet *>(engine)->CallCopyBufferTo(&text);
        S4R_Trace(reinterpret_cast<const char *>(0x00661A20), r->ptr ? r->ptr : msvc6::StringOps<char>::Nullstr());
        text.Free();
    }

    if (isHost) {
        for (uint32_t i = 0; i < static_cast<uint32_t>(game::CGameSettings::Current()->m_sessionPlayerCount); i++) {
            const unsigned addr = static_cast<unsigned>(game::CGameSettings::Current()->m_address[i]);
            if (!addr)
                continue;
            if (static_cast<game::net::CSimpleNet *>(engine)->CallIsListedOrCurrent(addr))
                continue;
            const int32_t samples = syncSamples[i];
            if (samples <= 0x14)
                continue;
            const int verdict = JudgeRatio(&syncSum[i], samples, stacks->channels / 2 + 1);
            if (verdict != 1) {
                const uint32_t target = CurrentTarget();
                CEvn_Logic     ev(0, 0, 0);
                CEvn_Event_ctor(&ev, 0xFA7u, static_cast<unsigned>(verdict == 0 ? -35 : 35), 0, 0);
                ev.player  = 0;
                ev.logic18 = 0;
                ev.logic1c = 0;
                ev.vtable  = reinterpret_cast<const void *>(static_cast<uintptr_t>(game::net::CNet_Event::kVtable));
                ev.extra   = target;
                uint8_t buf[0x22];
                *reinterpret_cast<uint16_t *>(buf) = 0x40F;
                __builtin_memcpy(buf + 2, &ev, 0x20);
                const unsigned to = static_cast<unsigned>(game::CGameSettings::Current()->m_address[i]);
                static_cast<game::net::CSimpleNet *>(engine)->CallSendPacket(to, 0xC21, buf, 0x22, 0, 1);
                const char *const name = ((const char *(CC_THISCALL *)(void *, unsigned))VFUNC(engine, 11))(
                    engine, static_cast<unsigned>(game::CGameSettings::Current()->m_address[i]));
                S4R_Trace(reinterpret_cast<const char *>(verdict == 0 ? 0x00661BD4 : 0x00661BA4), i, name);
            }
            syncSamples[i] = 0;
            syncSum[i]     = 0;
        }
    }

    if (SendState() == 0xA) {
        if (!loginStamp)
            loginStamp = Now();
        const uint32_t now = Now();
        if (loginStamp + 1000u < now) {
            S4R_ListDispatch(sendTarget, 0x415u, 1);
            const uint32_t retries = loginRetries + 1;
            loginRetries           = retries;
            S4R_Trace(reinterpret_cast<const char *>(0x00661B70));
            loginStamp = Now();
            if (loginRetries > static_cast<uint32_t>(LoginTimeoutMs() / 1000)) {
                GameState state = {&::game::states::menus::CStateMessageBox::Create, 0x968};
                ::game::StateList::Instance().Insert(::game::StateList::Head(), &state);
                GameState next = {&::game::states::menus::CStateMainMenu::Create, 0};
                ::game::StateList::Instance().Insert(::game::StateList::Head(), &next);
                ::game::CGameStateHandler::StateListChanged() = 1;
            }
        }
    }
    if (SendState() == 0x28) {
        const uint32_t timeout = RequestTimeoutMs();
        const uint32_t now     = Now();
        if (lobbyRequestStamp + timeout < now) {
            CEvn_Event ev(0xFA1u, 0u, 0u);
            engine::IEventEngine::Current()->SendAMessage(ev);
            lobbyRequestStamp = Now();
        }
    }
    const int state = SendState();
    if ((state == 0x1E || state == 0x12) && notReadyStamp) {
        bool start = true;
        if (S4R_CGameSettings_CountHumans(game::CGameSettings::Current()) > 1) {
            const uint32_t timeout = RequestTimeoutMs();
            const uint32_t now     = Now();
            start                  = notReadyStamp + timeout < now;
            if (start)
                S4R_Trace(reinterpret_cast<const char *>(0x00661B1C));
        }
        if (start)
            S4R_ListDispatch(sendTarget, 0x3F7u, 0);
    }
    if (SendState() == 0x1B) {
        if (!startTickStamp)
            startTickStamp = Now();
        const uint32_t timeout = StartTickTimeoutMs();
        const uint32_t now     = Now();
        if (startTickStamp + timeout < now) {
            S4R_Trace(reinterpret_cast<const char *>(0x00661AD0));
            S4R_ListDispatch(sendTarget, 0x3FBu, 0);
        }
    }
    if (SendState() == 0xF) {
        if (!lobbyMissingStamp)
            lobbyMissingStamp = Now();
        const uint32_t timeout = LobbyMissingTimeoutMs();
        const uint32_t now     = Now();
        if (timeout + lobbyMissingStamp < now) {
            S4R_Trace(reinterpret_cast<const char *>(0x00661A7C));
            S4R_ListDispatch(sendTarget, 0x3F6u, 0);
        }
    }
    if (b09)
        StartGameStep();
    else
        CheckLobbyTimeouts();
    return false;
}

/* 0x579DE0 (thiscall, no argument; plain ret; al = 1 on every path). When the current target shares a bit with the sync mask
 * (0x66480C): nothing. With an empty queue: the packet 0x41F (the tick and the player, 5 bytes) with deliverAsync, then 0x57E2D0 on
 * the stacks with the state 0. Else each queued event gets the tick, goes to the stacks (AddEvent) and, cleared of the player and
 * handled bytes, into the packet 0x41E with its data; then 0x57E2D0 with the count and, with deliverAsync, the packet is sent.
 * bug of the original kept: the limits (the data ends below +0x4E4, at most 15 events) are tested only for events with data, and
 * the data limit does not count the 0x20 bytes of the event, so the object can be overrun. */
bool CGameHost::FlushEventQueue()
{
    if (game::states::game::CStateGame::SyncPlayerMask() & CurrentTarget())
        return true;
    if (queueCount == 0) {
        struct __attribute__((packed)) {
            uint32_t tick;
            uint8_t  player;
        } record;
        record.player = static_cast<uint8_t>(game::CPlayerManager::LocalPlayer());
        record.tick   = CurrentTarget();
        if (deliverAsync)
            SendToEachClient(0x41F, &record, 5, NULL, 0, 1);
        const uint32_t tick = CurrentTarget();
        stacks->SetStateAt(static_cast<int32_t>(tick), static_cast<uint32_t>(game::CPlayerManager::LocalPlayer() - 1), 0);
        return true;
    }

    packet.playerIndex = static_cast<uint8_t>(
        (packet.playerIndex & 0xF0) | ((game::CPlayerManager::LocalPlayer() - 1) & 0xF));
    packet.id   = 0x41E;
    packet.tick = CurrentTarget();
    uint32_t n    = 0;
    uint8_t *dest = packet.events;
    while (queueCount != 0) {
        QueueNode *const node = queueSentinel->next;
        CEvn_Logic *const ev  = reinterpret_cast<CEvn_Logic *>(node->event);
        if (ev->logic18) {
            if (reinterpret_cast<uintptr_t>(dest) + ev->logic1c >= reinterpret_cast<uintptr_t>(this) + 0x4E4)
                break;
            if (n == 0xF)
                break;
        }
        ev->extra = packet.tick;
        stacks->AddEvent(ev);
        node->event[0x1E] = 0;
        node->event[0x1F] = 0;
        node->event[0x14] = 0;
        node->event[0x15] = 0;
        node->event[0x16] = 0;
        node->event[0x17] = 0;
        __builtin_memcpy(dest, node->event, 0x20);
        dest += 0x20;
        const void *const data = reinterpret_cast<const void *>(static_cast<uintptr_t>(ev->logic18));
        if (data) {
            __builtin_memcpy(dest, data, ev->logic1c);
            ev->logic18 = 0;
            dest += ev->logic1c;
        }
        QueueNode *after;
        EraseQueueNode(&after, queueSentinel->next); /* inline in the original */
        n++;
    }
    packet.eventCount = (packet.eventCount & ~0xFu) | (n & 0xFu);
    const uint32_t tick = CurrentTarget();
    stacks->SetStateAt(static_cast<int32_t>(tick), static_cast<uint32_t>(game::CPlayerManager::LocalPlayer() - 1), n);
    if (deliverAsync)
        SendToEachClient(0x41E, &packet, static_cast<uint32_t>(dest - reinterpret_cast<uint8_t *>(&packet)), NULL, 0, 1);
    return true;
}

/* 0x57E9C0 (cdecl, no arguments; ret 0; returns eax): see the header. The constructor 0x57EA30 is called through its address; its
   result is this, the listing's last instruction. */
void *CGameHost::CreateEngine()
{
    if (game::net::SWinsockLibrary::WSAStartup() == nullptr)
        return NULL;
    void *const block = game_new(0x11AC);
    if (!block)
        return NULL;
    return NetEngineConstruct(block);
}

/* 0x579490 (thiscall, no arguments; ret 0; always true): see the header. The two pushes are the inlined PushStateInlined of the
   listing (a node before the list head, the value copied, the size up by one). */
bool CGameHost::StartGameStep()
{
    if (!sendTarget || SendState() != 5)
        return true;
    if (unk24 == 0) {
        unk24 = Now();
        return true;
    }
    const uint32_t interval = ClientIntervalMs();
    if (interval + unk24 >= Now())
        return true;
    unk24 = Now();
    game::CGameStateHandler::PushStateInlined(reinterpret_cast<GameStateFactory>(static_cast<uintptr_t>(0x004DC020u)), 0x972);
    game::CGameStateHandler::PushStateInlined(reinterpret_cast<GameStateFactory>(static_cast<uintptr_t>(0x004CBEF0u)), 0);
    game::CGameStateHandler::StateListChanged() = 1;
    ((void(CC_THISCALL *)(void *, unsigned))VFUNC(engine, 13))(engine, clients->first->address);
    game::CGameSettings *const settings = game::CGameSettings::Current();
    if (settings) {
        S4R_CGameSettings_dtor(settings);
        game_delete(settings);
    }
    game::CGameSettings::Current() = NULL;
    return true;
}

/* 0x578EC0 (thiscall, no arguments; ret 0; returns eax): see the header. The engine's slot 15 is called with each slot's address. */
int32_t CGameHost::FindLocalSlot()
{
    if (game::CGameSettings::Current()->m_playerCount <= 0)
        return -1;
    for (int32_t i = 0;;) {
        const unsigned addr = static_cast<unsigned>(game::CGameSettings::Current()->m_address[i]);
        if (static_cast<game::net::CSimpleNet *>(engine)->CallIsListedOrCurrent(addr))
            return i;
        ++i;
        if (i >= game::CGameSettings::Current()->m_playerCount)
            return -1;
    }
}

/* 0x57B130 (thiscall, six stack arguments; ret 0x18): see the header. The message is 0x404 bytes at most, the listing's frame from its
   start at esp+0x18 to the return address; a longer one is not sent here (the original would overwrite its return address). */
void CGameHost::SendToEachClient(int32_t kind, const void *payload, uint32_t payloadLen, const void *extra, uint32_t extraLen,
                                 uint32_t sendMode)
{
    if (!deliverAsync)
        return;
    const uint32_t size = payloadLen + extraLen + 2;
    uint8_t        message[0x404];
    if (size > sizeof(message))
        return;
    *reinterpret_cast<uint16_t *>(message) = static_cast<uint16_t>(kind);
    if (payload)
        __builtin_memcpy(message + 2, payload, payloadLen);
    if (extra)
        __builtin_memcpy(message + 2 + payloadLen, extra, extraLen);
    const uint32_t flag = (kind == 0x41F || kind == 3 || kind == 0x410) ? 0u : 1u;
    for (int32_t i = 0; i < clients->Count(); ++i) {
        const unsigned address = clients->AddressAt(i);
        static_cast<game::net::CSimpleNet *>(engine)->CallSendPacket(address, 0xC21, message, size, sendMode, flag);
    }
}

/* 0x575080 (thiscall, no arguments; plain ret): see the header. The 6-byte message is the word 3 and the time (a packed
   layout: the dword at offset 2), sent with the original's arguments; the stamp is taken again after the loop. */
void CGameHost::SendLobbyPing()
{
    if (unk24 != 0) {
        const uint32_t first = Now();
        if (unk24 + 0x3E8u >= first)
            return;
    }
    const uint32_t time = Now();
    uint8_t        message[6];
    *reinterpret_cast<uint16_t *>(message) = 3;
    __builtin_memcpy(message + 2, &time, sizeof(time));
    for (int32_t i = 0; i < clients->Count(); ++i) {
        const unsigned address = clients->AddressAt(i);
        static_cast<game::net::CSimpleNet *>(engine)->CallSendPacket(address, 0xC21, message, sizeof(message), 0, 1);
    }
    unk24 = Now();
}

/* 0x574F20 (thiscall, no arguments; plain ret): see the header. The listing's flag byte (set when a client was removed) and the
   client count are kept as they are: the count is read again only after a removal, and the scan then restarts at index 1. */
void CGameHost::CheckLobbyTimeouts()
{
    if (SendState() != 3)
        return;
    SendLobbyPing();
    if (lobbyStamp20 + 0x1F40u < Now())
        S4R_ListDispatch(sendTarget, 0x40B, 0);
    const uint32_t now     = Now();
    bool           changed = false;
    int32_t        count   = clients->Count();
    for (int32_t i = 0; i < count; ++i) {
        CClient *const c = clients->first + i;
        if (c->f0c == 0) {
            c->f0c = now;
            continue;
        }
        if (c->f0c + ClientIntervalMs() >= now)
            continue;
        const unsigned address = c->address;
        const char    *name    = static_cast<game::net::CSimpleNet *>(engine)->CallStoreAddressAndConvert(address);
        S4R_Trace(reinterpret_cast<const char *>(0x00661C04), i, name);
        static_cast<game::net::CSimpleNet *>(engine)->CallRemoveMessagesForAddress(address);
        S4R_CGameSettings_ClaimSlot(static_cast<int32_t>(address), -1);
        clients->Remove(address);
        count   = clients->Count();
        changed = true;
        i       = 0; /* the loop's ++i makes the next index 1, as the listing does */
    }
    if (changed) {
        S4R_CStateLobbyGameSettings_RedrawStep();
        S4R_ListDispatch(sendTarget, 0x403, 0);
    }
    if (unkB8 != 0)
        S4R_ListDispatch(sendTarget, 0x412, 0);
}

/* 0x579750 (thiscall, one stack argument: the mask; ret 4). For each player of the mask other than the one 0x578EC0 gives: a clear
 * stamp of the row-1 stack is set to now. Else, past the kick timeout (0xA31B60), the player is dropped and event 0xFA9 goes to
 * everyone (SendTo) and to the engine. Past the shorter timeout (0xA31BA0) and 0xA31B40 after the last message, "Waiting for
 * Player" is traced and message 0x8D5 shows his name. When something was done, 0x57B130 sends 0x410. */
void CGameHost::WaitForPlayers(uint32_t mask)
{
    bool           done = false;
    const uint32_t now  = Now();
    for (uint32_t i = 0; i < static_cast<uint32_t>(game::CGameSettings::Current()->m_sessionPlayerCount); i++) {
        if (!(mask & (1u << (i & 31))))
            continue;
        if (static_cast<int>(i) == FindLocalSlot())
            continue;
        const uint32_t stamp = (*stacks->At(1, static_cast<int>(i)))->stamp18;
        if (stamp == 0) {
            (*stacks->At(1, static_cast<int>(i)))->stamp18 = now;
            continue;
        }
        if (static_cast<int32_t>(KickTimeoutMs() + stamp) < static_cast<int32_t>(now)) {
            S4R_Trace(reinterpret_cast<const char *>(0x00664188), i);
            const unsigned addr = static_cast<unsigned>(game::CGameSettings::Current()->m_address[i]);
            int            p    = 1;
            for (; p <= game::CPlayerManager::NumPlayers(); p++)
                if (game::CPlayerManager::Info(p).netAddress == addr)
                    break;
            DropPlayer(addr);
            const int  tick = Tick2();
            CEvn_Logic ev(0, 0, 0);
            CEvn_Event_ctor(&ev, 0xFA9u, static_cast<unsigned>(p), static_cast<unsigned>(tick), 0);
            ev.player  = static_cast<uint8_t>(p);
            ev.vtable  = CEvn_Logic_vftable;
            ev.logic18 = 0;
            ev.logic1c = 0;
            game::net::CNetGame::Current()->SendTo(&ev, 0xFF);
            const int  tick2 = Tick2();
            CEvn_Event ev2(0xFA9u, static_cast<unsigned>(p), static_cast<unsigned>(tick2));
            engine::IEventEngine::Current()->SendAMessage(ev2);
            ((void (CC_THISCALL *)(void *, unsigned))VFUNC(engine, 13))(
                engine, static_cast<unsigned>(game::CGameSettings::Current()->m_address[i]));
        } else {
            if (static_cast<int32_t>(WaitNoticeTimeoutMs() + stamp) >= static_cast<int32_t>(now))
                continue;
            if (waitStamp && waitStamp + WaitNoticeRepeatMs() >= now)
                continue;
            S4R_Trace(reinterpret_cast<const char *>(0x00664158), i);
            waitStamp = now;
            typedef MsvcWString *(CC_THISCALL * PlayerNameFn)(void *, MsvcWString *, int);
            MsvcWString        first, second;
            const MsvcWString *a  = ((PlayerNameFn)0x004F00C0)(game::CGameSettings::Current(), &first, static_cast<int>(i));
            const wchar_t     *wa = a->ptr ? a->ptr : msvcp_wstring_nullstr;
            const MsvcWString *b  = ((PlayerNameFn)0x004F00C0)(game::CGameSettings::Current(), &second, static_cast<int>(i));
            const wchar_t     *wb = b->ptr ? b->ptr : msvcp_wstring_nullstr;
            /* the original's buffer is 0x24 bytes and unchecked; the byte before it takes the 0 when wcstombs gives -1 */
            struct {
                char before;
                char text[0x80];
            } name;
            const int length = static_cast<int>(crt_wcstombs(name.text, wb, crt_wcslen(wa)));
            second.Free();
            first.Free();
            name.text[length] = 0;
            game::CTextMsgHandler::ShowMessageFmt(0x8D5, static_cast<int>(i + 1), 0, 1, name.text);
        }
        done = true;
    }
    if (done)
        SendToEachClient(0x410, NULL, 0, NULL, 0, 0);
}

CGameHost *CC_THISCALL S4R_CGameHost_Construct(CGameHost *self, uint8_t async)
{
    CGameHost *const r = self->Construct(async != 0);
    S4R_NO_TAIL_JUMP();
    return r;
}

bool CC_THISCALL S4R_CGameHost_Poll(CGameHost *self)
{
    const bool r = self->Poll();
    S4R_NO_TAIL_JUMP();
    return r;
}

bool CC_THISCALL S4R_CGameHost_FlushEventQueue(CGameHost *self)
{
    const bool r = self->FlushEventQueue();
    S4R_NO_TAIL_JUMP();
    return r;
}

void CC_THISCALL S4R_CGameHost_WaitForPlayers(CGameHost *self, uint32_t mask)
{
    self->WaitForPlayers(mask);
    S4R_NO_TAIL_JUMP();
}

int32_t CC_THISCALL S4R_CGameHost_FindLocalSlot(CGameHost *self)
{
    const int32_t r = self->FindLocalSlot();
    S4R_NO_TAIL_JUMP();
    return r;
}

void CC_THISCALL S4R_CGameHost_SendToEachClient(CGameHost *self, int32_t kind, const void *payload, uint32_t payloadLen,
                                                const void *extra, uint32_t extraLen, uint32_t sendMode)
{
    self->SendToEachClient(kind, payload, payloadLen, extra, extraLen, sendMode);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CGameHost_CheckLobbyTimeouts(CGameHost *self)
{
    self->CheckLobbyTimeouts();
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CGameHost_SendLobbyPing(CGameHost *self)
{
    self->SendLobbyPing();
    S4R_NO_TAIL_JUMP();
}

void *CC_CDECL S4R_CGameHost_CreateEngine()
{
    void *const r = CGameHost::CreateEngine();
    S4R_NO_TAIL_JUMP();
    return r;
}

bool CC_THISCALL S4R_CGameHost_StartGameStep(CGameHost *self)
{
    const bool r = self->StartGameStep();
    S4R_NO_TAIL_JUMP();
    return r;
}
