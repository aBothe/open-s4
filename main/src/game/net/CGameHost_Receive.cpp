/*
 * CGameHost_Receive.cpp - 0x575100: CGameHost::ReceiveMessages, the receive step of CGameHost::Poll (0x574970)
 * (thiscall, no arguments, plain ret)
 *
 *   while the engine has a message (slot 6 with -1): pop it (slot 7); a failed pop is traced with the engine's error text;
 *   a message goes to HandleMessage (its sender, then its kind). Names are by use; the engine's slots 6, 7 and 9 are not
 *   wrapped in CSimpleNet, so they are called through VFUNC (as CGameHost.cpp does).
 *
 * The send target (CGameHost +0x0C) and the client list (+0x10) are read as the listing does. Calls of the original that are
 * rebuilt: CClientList::ContainsAddress (0x5730C0), IndexOfAddress (0x573160), S4R_ListDispatch (0x59BAB0),
 * CStateLobbyGameSettings::RedrawStep (0x57D300), the trace (0x4F69B0), CSimpleNet slots 2, 8 and 15 (wrappers).
 */
#include "s4.h"
#include "msvc6.h"
#include "msvc6_string.h"
#include "UnwindGuard.hpp"
#include "BBSupportImports.h"
#include "Win32Imports.h"
#include "CInputProcessor.hpp"
#include "game/CGameSettings.hpp"
#include "game/net/CGameHost.hpp"
#include "game/net/CClient.hpp"
#include "game/net/CClientList.hpp"
#include "game/net/CSimpleNet.hpp"
#include "game/net/NetLog.hpp"
#include "game/net/SPollMessage.hpp"
#include "game/net/CGameHost_Receive.hpp"
#include "game/states/lobby/CStateLobbyGameSettings.hpp"

using game::CGameSettings;
using game::net::CClient;
using game::net::CClientList;
using game::net::CGameHost;
using game::net::CSimpleNet;
using game::net::SPollMessage;
using msvc6::MsvcString;

static_assert(sizeof(CClient) == 0x20, "game::net::CClient (the list stride of the stamp write)");

namespace {

/* the message kinds of this step (the 16-bit kind at +0 of a message) */
constexpr uint16_t kKindPing = 3;          /* from a client: answered with the kind 4 reply */
constexpr uint16_t kKindStamp = 4;         /* the time stamp of a player: the round trip of each known sender */
constexpr uint16_t kKindListFirst = 0x3E8; /* the list dispatch range: 0x3E8 up to 0x420 */
constexpr uint16_t kKindListEnd = 0x421;
constexpr uint16_t kKindReplySend = 0xC21; /* the id of the reply packet that the kind 4 reply is sent with */

/* the send target (CGameHost +0x0C) as far as this step reads it: +8 is its state (0x11 blocks the 0x3E8 dispatch, 5 takes
 * the stamp of the ping reply). The class of the target is not known. */
struct SSendTargetHead {
    uint32_t word00;
    uint32_t word04;
    uint32_t state08;
};
static_assert(offsetof(SSendTargetHead, state08) == 8, "the send target's state");

/* the kinds that are dispatched without the sender check (0x3E9, 0x3F5, 0x3FE, 0x3FF, 0x40E and 0x408) */
bool IsDirectListKind(uint16_t kind)
{
    switch (kind) {
    case 0x3E9:
    case 0x3F5:
    case 0x3FE:
    case 0x3FF:
    case 0x40E:
    case 0x408:
        return true;
    default:
        return false;
    }
}

/* slot 6 (thiscall, one argument, ret 4; returns bool): wait for a message, the timeout in ms (-1: no limit) */
bool WaitForMessage(void *engine, int32_t timeoutMs)
{
    return reinterpret_cast<bool (CC_THISCALL *)(void *, int32_t)>(VFUNC(engine, 6))(engine, timeoutMs);
}

/* slot 7 (thiscall, two arguments: the message pointer out and a dword out; ret 8; returns bool): pop the front message */
bool PopMessage(void *engine, SPollMessage **msg, uint32_t *extra)
{
    /* CSimpleNet::ReceivePacket takes the out pointers as dword slots: the message pointer is the data out */
    return static_cast<CSimpleNet *>(engine)->ReceivePacket(reinterpret_cast<uint32_t *>(msg), extra);
}

/* slot 9 (thiscall, no arguments; plain ret; returns the dword at +0x17C): the sender address of the message popped last */
uint32_t CurrentSender(void *engine)
{
    return static_cast<CSimpleNet *>(engine)->ReturnDword17C();
}

CSimpleNet *Net(CGameHost *self) { return static_cast<CSimpleNet *>(self->engine); }

/* the failed pop: the engine's error text is traced (slot 2 gives it as a string, the text is read from the returned string) */
void TracePopFailed(void *engine)
{
    MsvcString error; /* the out string of slot 2; released after the trace, as the listing does */
    MsvcString *const text = static_cast<CSimpleNet *>(engine)->CallCopyBufferTo(&error);
    msvc6::UnwindGuard releaseError([&] { error.ReleaseShared(); }); /* armed only once the engine has filled it */
    S4R_Trace("Gamehost.cpp: PopMessage() failed with error %s!", text->CStr());
}

/* the kind 3 message from a client that is in the list: the kind becomes 4 and the same 6 bytes go back to the sender
 * (packet 0xC21); the target's stamp (+0x24) is set when its state is 5 */
void AnswerPing(CGameHost *self, SPollMessage *msg)
{
    if (!self->clients->ContainsAddress(CurrentSender(self->engine)))
        return;
    msg->kind = kKindStamp;
    Net(self)->CallSendPacket(CurrentSender(self->engine), kKindReplySend, msg, 6, 0, 1);
    if (static_cast<const SSendTargetHead *>(self->sendTarget)->state08 == 5)
        self->unk24 = winapi::winmm::timeGetTime();
}

/* the kind 4 message: for each player of the session whose address is the sender's, its round trip (now minus the stamp of
 * the message) goes to m_258[i], the redraw step runs, and the client of the sender gets the time of now (+0xC) */
void RecordStamps(CGameHost *self, SPollMessage *msg)
{
    for (uint32_t i = 0; i < static_cast<uint32_t>(CGameSettings::Current()->m_sessionPlayerCount); ++i) {
        const uint32_t sender = CurrentSender(self->engine);
        if (static_cast<uint32_t>(CGameSettings::Current()->m_address[i]) != sender)
            continue;
        const uint32_t elapsed = winapi::winmm::timeGetTime() - msg->Stamp();
        CGameSettings::Current()->m_258[i] = static_cast<int32_t>(elapsed);
        game::net::NetLog::Latency(i, elapsed);
        S4R_CStateLobbyGameSettings_RedrawStep();
        const uint32_t now = winapi::winmm::timeGetTime();
        const int32_t index = self->clients->IndexOfAddress(CurrentSender(self->engine));
        self->clients->first[index].f0c = now; /* the index is not checked, as in the listing (-1 writes before the array) */
    }
}

/* the list dispatch with the payload (the message from +2): the target's table handles the kind */
void Dispatch(CGameHost *self, SPollMessage *msg, uint16_t kind)
{
    S4R_ListDispatch(self->sendTarget, kind, msg->PayloadAddress());
}

/* a kind from an address that is neither a client nor the host: traced with the four bytes of the address */
void TraceUnknownSender(uint16_t kind, uint32_t sender)
{
    S4R_Trace("Game Msg %d from unknown IP %d.%d.%d.%d got !", static_cast<int>(kind), static_cast<int>(sender & 0xFF),
              static_cast<int>((sender >> 8) & 0xFF), static_cast<int>((sender >> 16) & 0xFF), static_cast<int>(sender >> 24));
}

/* one message: from this machine it is ignored; then by kind */
void HandleMessage(CGameHost *self, SPollMessage *msg)
{
    if (Net(self)->CallIsListedOrCurrent(CurrentSender(self->engine))) {
        S4R_Trace("CGameHost.cpp: Msg from localhost ignored!");
        return;
    }

    const uint16_t kind = msg->kind;
    if (kind == kKindPing) {
        AnswerPing(self, msg);
        return;
    }
    if (kind == kKindStamp) {
        RecordStamps(self, msg);
        return;
    }
    if (kind < kKindListFirst || kind >= kKindListEnd)
        return;
    if (kind == kKindListFirst) {
        /* 0x3E8: not while the flag at +9 is set, or while the target's state is 0x11 */
        if (self->b09 || static_cast<const SSendTargetHead *>(self->sendTarget)->state08 == 0x11)
            return;
        Dispatch(self, msg, kind);
        return;
    }
    if (IsDirectListKind(kind)) {
        Dispatch(self, msg, kind);
        return;
    }

    /* the other kinds: the sender must be a client or the host's address (m_hostAddress, +0x2C of the settings) */
    const uint32_t sender = CurrentSender(self->engine);
    if (!self->clients->ContainsAddress(sender) && sender != static_cast<uint32_t>(CGameSettings::Current()->m_hostAddress)) {
        TraceUnknownSender(kind, sender);
        return;
    }
    Dispatch(self, msg, kind);
}

} // namespace

/* 0x575100: the receive loop (see the top of the file) */
void CGameHost::ReceiveMessages()
{
    if (!WaitForMessage(engine, -1))
        return;
    for (;;) {
        SPollMessage *msg = nullptr;
        uint32_t extra = 0;
        if (!PopMessage(engine, &msg, &extra)) {
            TracePopFailed(engine);
            return;
        }
        if (msg)
            HandleMessage(this, msg);
        if (!WaitForMessage(engine, -1))
            return;
    }
}

/* the hook entry: the member above */
void CC_THISCALL S4R_CGameHost_ReceiveMessages(CGameHost *self)
{
    self->ReceiveMessages();
}
