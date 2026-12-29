/**
 * @file CNetGame.cpp
 * @brief CNetGame
 * @details
 *   CNetGame (CNetGame.hpp): the front of the session at g_pNetGame (vtable 0x604058, RTTI name INetworkEngine); its constructor (0x57C6B0) and NetGame::Start (0x57C730, ret 0x10) are rebuilt. Start keeps one original helper as a direct call: the netgame.ini reader 0x5754C0 (0x1A2C-byte frame). CMessageStacks::Construct (0x57DCF0) is rebuilt in CMessageStacks.cpp. CGameHost::SetStacksOnce (0x579620) is rebuilt in CGameHost.cpp
 */

/* CNetGame.cpp - CNetGame (CNetGame.hpp): the front of the session at g_pNetGame */
#include "config/ConfigVariables.hpp"
#include "s4.h"
#include "engine/IEventEngine.hpp"
#include "game/net/CNetGame.hpp"
#include "game/net/CGameHost.hpp"
#include "game/net/CNet_Event.hpp"
#include "game/net/CMessageStacks.hpp"
#include "game/CPlayerManager.hpp"
#include "util/CTraceRing.hpp"
using engine::CEvn_Event;
using engine::CEvn_Logic;
using game::net::CGameHost;
using game::net::CMessageStacks;
using game::net::CNetGame;
using msvc6::MsvcString;

/* 0x4CA690 (ret 8) */
MsvcString *CNetGame::AddressText(MsvcString *out, unsigned addr) { return host->AddressText(out, addr); }

/* 0x57CA90 (ret 8): the event goes to the host as a network event (the vtable 0x603F70 of CNet_Event) */
void CNetGame::SendTo(CEvn_Event *ev, uint8_t mask)
{
    CEvn_Logic *src = (CEvn_Logic *)ev;
    CEvn_Logic  net(src->type, src->wParam, src->player);
    net.lParam  = src->lParam;
    net.extra   = src->extra; /* copied, not taken from the event engine as a new event does */
    net.logic18 = src->logic18;
    net.logic1c = src->logic1c;
    net.vtable  = (const void *)game::net::CNet_Event::kVtable;
    host->SendAsyncMessage(&net, mask);
}

/* 0x57C880 (thiscall, four stack arguments; ret 0x10): the message is traced into the sync ring (format 0x664980: type, player,
 * wParam, lParam). A player whose record is not active gets nothing, unless the type is 0xFA2. Otherwise a CEvn_Logic-shaped
 * event with the vtable 0x603F70 (CNet_Event), the player byte and the lParam goes to the host's queue (0x57A050, thiscall with
 * the event as one stack argument, ret 4). The result is the eax of the original: (eax & ~0xFF) | 1 on every path, where eax is
 * the queue's result when the message is sent, and the player index times 48 when it is not. The SEH frame of the original
 * holds only the old fs:[0] and the state word (set to 0 before the event is built); the frame is not reproduced. */
uint32_t CNetGame::SendNetMessage(uint32_t type, uint32_t wParam, uint32_t lParam, uint32_t player)
{
    if (util::STraceEntry *entry = util::CTraceRing::Instance().Next()) {
        entry->format = "INetworkEngine::SendNetMessage(): msg %u, owner %i, wparam 0x%08x, wparam 0x%08x.";
        entry->a = type;
        entry->b = player;
        entry->c = wParam;
        entry->d = lParam;
    }
    const bool active = game::CPlayerManager::Info(static_cast<int>(player)).active != 0;
    if (!active && type != 0x0FA2u)
        return ((player * 0x30u) & 0xFFFFFF00u) | 1u;

    engine::CEvn_Logic ev(type, wParam, static_cast<uint8_t>(player));
    ev.lParam = lParam;
    ev.vtable = reinterpret_cast<const void *>(static_cast<uintptr_t>(game::net::CNet_Event::kVtable));
    const uint32_t queued = host->QueueEvent(&ev);
    return (queued & 0xFFFFFF00u) | 1u;
}

/* 0x57C980 (thiscall, one stack argument: the event, a CEvn_Logic; ret 4; returns eax). The trace (0x664980: type, player, wParam,
 * lParam) is written first, always. A player whose record is not active gets nothing, unless the type is 0xFA2 (the skip path returns
 * the event pointer in eax). Otherwise the event is copied field by field (not with the constructor: the handled byte is 0, the vtable
 * is 0x603F70) and queued on the host (CGameHost::QueueEvent). The result is (value & ~0xFF) | 1. The original's copy has one dead dword
 * past the event (frame slot); its SEH frame only cleans up and is not reproduced. */
uint32_t CNetGame::Send(engine::CEvn_Event *evBase)
{
    engine::CEvn_Logic *const ev = reinterpret_cast<engine::CEvn_Logic *>(evBase);
    if (util::STraceEntry *entry = util::CTraceRing::Instance().Next()) {
        entry->format = "INetworkEngine::SendNetMessage(): msg %u, owner %i, wparam 0x%08x, wparam 0x%08x.";
        entry->a = ev->type;
        entry->b = ev->player;
        entry->c = ev->wParam;
        entry->d = ev->lParam;
    }
    const bool active = game::CPlayerManager::Info(static_cast<int>(ev->player)).active != 0;
    if (!active && ev->type != 0x0FA2u)
        return (static_cast<uint32_t>(reinterpret_cast<uintptr_t>(ev)) & 0xFFFFFF00u) | 1u;

    engine::CEvn_Logic copy(ev->type, ev->wParam, ev->player);
    copy.vtable  = reinterpret_cast<const void *>(static_cast<uintptr_t>(game::net::CNet_Event::kVtable));
    copy.lParam  = ev->lParam;
    copy.extra   = ev->extra;
    copy.logic18 = ev->logic18;
    copy.logic1c = ev->logic1c;
    const uint32_t queued = host->QueueEvent(&copy);
    return (queued & 0xFFFFFF00u) | 1u;
}

/* 0x57CC30 (thiscall, one stack argument: the event out; ret 4; returns out). The host's next event goes into out through
 * CGameHost::NextEvent (0x57A2F0, thiscall, one stack argument, ret 4). The original leaves ecx at 0 on return (a saved copy is
 * restored from the stack); no caller reads ecx. */
engine::CEvn_Logic *CNetGame::FetchHostEvent(engine::CEvn_Logic *out)
{
    return host->NextEvent(out);
}

/* 0x57C6B0 - constructor: fields as in the original (the host is made later by Start) */
CNetGame::CNetGame(bool flag)
{
    isHost   = 0;
    pad05[0] = 0;
    pad05[1] = 0;
    host     = NULL;
    usesNetwork   = flag;
    setup10  = SetupA();
    setup14  = SetupB();
}

/* 0x57C6B0 thunk: the constructor on the block given (placement new); returns this */
void *CC_THISCALL S4R_CNetGame_ctor(CNetGame *self, bool flag)
{
    return new (self) CNetGame(flag);
}

/* Original helpers that Start calls (direct calls to their addresses; each is kept for the reason given):
 *   0x5754C0  THISCALL (1 arg): the netgame.ini reader, 0x1A2C-byte frame with the module file name
 *   CMessageStacks::Construct (0x57DCF0) is rebuilt in CMessageStacks.cpp; CGameHost::SendMessagePairA (0x574680) and
 *   SendMessagePairB (0x5795E0) are rebuilt in CGameHost.cpp; Start calls them */
#define CGameHost_LoadIni_Original   ((void (CC_THISCALL *)(void *, const char *))0x005754C0u)

/* 0x57C730 - NetGame::Start: the host is made on first use, then the session is set up from the arguments.
 * Its C++ exception frame (the original's cleanup) is not reproduced: the helpers do not throw in these paths. */
bool CC_THISCALL S4R_CNetGame_Start(CNetGame *self, bool localCreator, int messagePairFlag, int playerCount, const char *iniName)
{
    self->isHost = localCreator;
    if (self->host == NULL) {
        void *p = game_new(0x4F0);
        self->host = p ? static_cast<CGameHost *>(p)->Construct(self->usesNetwork != 0) : NULL;
    }
    CGameHost *host = self->host;
    if (host->refusesStart)
        return false;

    if (iniName) {
        CGameHost_LoadIni_Original(host, iniName);
        self->isHost = game::CGameSettings::Current()->isHost; /* the settings' flag, set by the INI reader */
        return true;
    }
    if (!self->usesNetwork && playerCount) {
        /* the object of 0x65C bytes (game_new) is made and set up by CMessageStacks::Construct (0x57DCF0), whose first argument is the player count */
        void *obj = game_new(0x65C);
        void *made = NULL;
        if (obj)
            made = new (obj) CMessageStacks(playerCount, 0, game::CGameSettings::Current()->m_298);
        S4R_CGameHost_SetStacksOnce(host, (CMessageStacks *)made);
        return true;
    }
    if (self->isHost)
        host->SendMessagePairA(static_cast<uint32_t>(messagePairFlag));
    else
        host->SendMessagePairB(static_cast<uint32_t>(messagePairFlag));
    return true;
}

/* the dword at 0xA31BE0 that NetSaveDone passes to the host's SetStackTimers */
static uint32_t &NetSaveStackTimers()
{
    return reinterpret_cast<uint32_t &>(::config::ConfigVariables::Value(::config::ConfigVariable::NETWORK_SaveingTimeout));
}

/* 0x57CC60 (thiscall, no arguments; ret 0): the host (+8) gets SetStackTimers (0x57BF60) with the dword at 0xA31BE0.
 * Nothing is done without a host. */
void CNetGame::NetSaveDone()
{
    if (host)
        host->SetStackTimers(NetSaveStackTimers());
}

MsvcString *CC_THISCALL S4R_CNetGame_AddressText(CNetGame *self, MsvcString *out, unsigned addr) { return self->AddressText(out, addr); }
void CC_THISCALL S4R_CNetGame_SendTo(CNetGame *self, CEvn_Event *ev, uint8_t mask) { self->SendTo(ev, mask); }
void CC_THISCALL S4R_CNetGame_NetSaveDone(CNetGame *self)
{
    self->NetSaveDone();
    S4R_NO_TAIL_JUMP();
}

/* 0x57C860 (thiscall, no argument; plain ret): with usesNetwork and a host, the host's 0x574970 answers (the original jumps there, and
 * the callers test al only); otherwise true. The callers in the lobby states still call the address. */
bool CNetGame::Poll()
{
    if (usesNetwork && host)
        return host->Poll();
    return true;
}

/* 0x57CB40 (thiscall, no argument; ret 0). The C++ exception frame of the original (no catch block) is not reproduced. The
 * event is taken from the host by FetchHostEvent (0x57CC30).
 * The copy is a CEvn_Logic with the fields of the event: type, wParam, lParam, extra, the 0x18 and 0x1C words, the player byte, and
 * the handled byte 0 (the constructor). The original's eax at the exit is the address of the local event (with its low byte set to
 * 1); no caller reads it, so the function is void here. */
void CNetGame::Pump()
{
    while (usesNetwork && Poll()) {
    }
    for (;;) {
        /* the event buffer of the original (its vtable is set by the host's fetch, nothing is constructed here) */
        alignas(8) unsigned char raw[sizeof(engine::CEvn_Logic)];
        engine::CEvn_Logic *const out = reinterpret_cast<engine::CEvn_Logic *>(raw);
        FetchHostEvent(out);
        if (out->player == 0)
            return;
        engine::CEvn_Logic copy(out->type, out->wParam, out->player);
        copy.lParam  = out->lParam;
        copy.extra   = out->extra;
        copy.logic18 = out->logic18;
        copy.logic1c = out->logic1c;
        engine::IEventEngine::Current()->SendAMessage(copy);
    }
}

bool CC_THISCALL S4R_CNetGame_Poll(CNetGame *self)
{
    const bool result = self->Poll();
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_CNetGame_Pump(CNetGame *self)
{
    self->Pump();
    S4R_NO_TAIL_JUMP();
}

/* the hook entry of 0x57C980 (thiscall, ret 4; the eax of the original is returned) */
uint32_t CC_THISCALL S4R_CNetGame_Send(CNetGame *self, CEvn_Event *ev)
{
    const uint32_t result = self->Send(ev);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* the hook entry of 0x57CC30 (thiscall, ret 4; returns the event argument) */
engine::CEvn_Logic *CC_THISCALL S4R_CNetGame_FetchHostEvent(CNetGame *self, engine::CEvn_Logic *out)
{
    engine::CEvn_Logic *const result = self->FetchHostEvent(out);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* the hook entry of 0x57C880 (thiscall, ret 0x10; the eax of the original is returned) */
uint32_t CC_THISCALL S4R_CNetGame_SendNetMessage(CNetGame *self, uint32_t type, uint32_t wParam, uint32_t lParam, uint32_t player)
{
    const uint32_t result = self->SendNetMessage(type, wParam, lParam, player);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x5AFEF6 (cdecl, one argument: the block): operator delete */
#define OPERATOR_DELETE(block) msvc6::OperatorDelete((block))

/* 0x57C710 - the destructor body: the vtable is stored first, then the host (+8) is released through slot 0 of its vtable
 * with flag 1 (the original's call: ecx = host, one stack argument 1), and the pointer is cleared */
void CNetGame::DtorBody()
{
    CGameHost *h = host;
    if (h) {
        h->CallDeletingDestructor(1);
        host = NULL;
    }
}

CNetGame::~CNetGame()
{
    DtorBody();
}

/* 0x57C6F0 - the scalar deleting destructor: runs the body, then frees the object when bit 0 of flags is set */
void *CNetGame::DeletingDestructor(uint8_t flags)
{
    DtorBody();
    if (flags & 1)
        OPERATOR_DELETE(this);
    return this;
}

void *CC_THISCALL S4R_CNetGame_DeletingDestructor(CNetGame *self, uint8_t flags)
{
    void *r = self->DeletingDestructor(flags);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}


/* 0x57C710 (thiscall, no stack argument; plain ret): the destructor body only */
void CC_THISCALL S4R_CNetGame_DtorBody(game::net::CNetGame *self)
{
    self->DtorBody();
    S4R_NO_TAIL_JUMP();
}

/* 0x4D3170 (thiscall, no stack argument; plain ret): when usesNetwork is set, the host's LocalAddress (0x57B320, rebuilt as
 * S4R_CGameHost_LocalAddress) is returned for the host at +8; otherwise 127.0.0.1 (0x0100007F) */
uint32_t CC_THISCALL S4R_CNetGame_HostAddress(game::net::CNetGame *self)
{
    if (self->usesNetwork != 0) {
        return S4R_CGameHost_LocalAddress(self->host);    /* a tail jump, as the original's */
    }
    return 0x0100007F;
}
