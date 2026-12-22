/**
 * @file CStateLobbyConnect.cpp
 * @brief CStateLobbyConnect (0x5F4 bytes, vtable 0x5D9374)
 * @details
 *   `src/game/states/lobby/CStateLobbyConnect.cpp` (+ `.hpp`)
 *   factory 0x4CBEF0, ctor 0x4CBF50, deleting dtor 0x4CC110, dtor 0x4CC210, session element ctor 0x4CC130 and dtor 0x4CC170, Run 0x4CC280, Open 0x4CCE40
 *   The lobby connect screen (dialog 2): every 3 s the network is started (at once the first time). A failed start shows message 0x962 and goes back to the multiplayer type menu; a start that reports an error plays GUI sound 0x416. HandleEvent 0x4CC4A0 (the keys and the join, create and search commands) is not rebuilt; it runs as the original.
 *   Checked against the listing: the eight rebuilt functions and their hook bytes. Run in the game: the screen (Multiplayer, then icon c) is byte-identical to the original; the net start and the failure path in Run were not exercised.
 */

/*
 * CStateLobbyConnect.cpp - CStateLobbyConnect, the lobby connect screen (dialog 2). Rebuilt: the factory 0x4CBEF0, the
 * ctor 0x4CBF50, the deleting dtor 0x4CC110, the dtor body 0x4CC210, the element ctor 0x4CC130 and dtor 0x4CC170,
 * Run 0x4CC280 and Open 0x4CCE40 (original addresses). Not rebuilt: HandleEvent 0x4CC4A0 (the original runs).
 * Original code called by address (boundary): the CNetGame ctor 0x57C6B0 and start 0x57C730 (hooked elsewhere), the
 * net tick 0x57C860, the GUI sound 0x57D390 (S4R_PlayGuiSound, hooked elsewhere), the trace S4R_Trace 0x4F69B0, the allocator
 * 0x5B0242 / 0x5AFEF6, the CGameSettings ctor 0x4ED920 (hooked elsewhere; the object is made by placement new here),
 * the dialog procedure 0x5335F0, and the GUI, GFX, event and MSVCP60 imports.
 */
#include "s4.h"
#include "util/GameHeap.hpp"
#include "engine/IGuiEngine.hpp"
#include "engine/IGfxEngine.hpp"
#include "game/CGameSettings.hpp"
#include "game/CGameStateHandler.hpp"
#include "game/StateList.hpp"
#include "game/states/lobby/CStateLobbyConnect.hpp"
#include "game/net/CNetGame.hpp"
#include "game/states/lobby/CLobbySession.hpp"

using ::game::states::CGameState;
using ::game::states::lobby::CLobbySession;
using ::game::states::lobby::CStateLobbyConnect;

#define CONNECT_VTABLE_BASE   0x005D816C  /* CGameState's vtable, set by the ctor and the dtor */
#define CONNECT_VTABLE        0x005D9374  /* this state's vtable */
#define CONNECT_DIALOG        2           /* OpenDialog(2, proc) in Open, CloseDialog(2) in the dtor */
#define CONNECT_PROC          ((GuiDialogProc)0x005335F0) /* the dialog procedure of dialog 2 (original code) */
#define CONNECT_TEXT_ID       0x962       /* the message text of the failed network start */
#define CONNECT_ERR_STARTUP   0x416       /* the error report id of a network start or check failure */
#define CONNECT_NET_SIZE      0x18        /* CNetGame object size (game_new(0x18) of the callers) */
#define CONNECT_SETTINGS_SIZE 0x4C4       /* CGameSettings object size (0x4C4 bytes) */
#define CONNECT_SEARCH_MS     3000        /* the network start is retried every 3 s (0xBB8) */
#define CONNECT_SEARCH_START  (-6000)     /* the first retry is due at once: the clock starts 6 s back (0x1770) */
#define CONNECT_RENDER_MS     30          /* the screen is drawn at most every 30 ms (0x1E) */
#define CONNECT_NET_CTOR(mem, flag) S4R_CNetGame_ctor(reinterpret_cast<game::net::CNetGame *>(mem), (flag) != 0)
#define CONNECT_NET_START(net, a, b, c, d) S4R_CNetGame_Start(reinterpret_cast<game::net::CNetGame *>(net), (a) != 0, (b), (c), nullptr)
#define CONNECT_NET_TICK      ((void (CC_THISCALL *)(void *))0x0057C860)                            /* per frame */
#define CONNECT_TEXT_TRACE_SEARCH "GameHost: Unrecoverable network error while starting network for Game Search!" /* 0x65253C */

#define g_connectFlags        GAME_VAR(uint8_t, 0x007B75D3)  /* bit 0: the render clock is set, bit 1: the net clock is set */
#define g_connectRenderTime   GAME_VAR(DWORD, 0x007B7608)    /* the last frame (timeGetTime) */
#define g_connectNetTime      GAME_VAR(DWORD, 0x007B760C)    /* the last network start (timeGetTime, minus 6 s at the start) */
#define g_connectErrorCode    GAME_VAR(unsigned, 0x007B7610) /* the code of the last network error */
#define g_connectErrorShown   GAME_VAR(uint8_t, 0x007B75D0)  /* 1: an error is shown */
#define g_connectNameLimit    GAME_VAR(int, 0x007B75D8)      /* 11: set by the ctor; its reader is not in this file */
#define g_connectName         (*(msvc6::MsvcString *)0x007B75F8)  /* the narrow name (set to "" by the ctor) */
#define g_connectWideName     (*(msvc6::MsvcWString *)0x007B75E8) /* the wide name (a copy of the player's name, see the ctor) */

namespace game::states::lobby {

/* 0x4CBEF0: the factory; the state is made with the factory's one unused int, the object is 0x5F4 bytes */
CGameState *CC_CDECL CStateLobbyConnect::Create(int unused)
{
    void *mem = util::Alloc<CStateLobbyConnect>();
    if (mem == nullptr)
        return nullptr;
    return new (mem) CStateLobbyConnect(unused);
}

/* 0x4CC130: a session's strings start empty. The allocator byte of each string is the top byte of the element's
 * address (the original pushes ecx and copies byte 3 of the pushed value, the high byte of the address). */
void CStateLobbyConnect::InitSession(CLobbySession *s)
{
    const char tag = (char)((uintptr_t)s >> 24);
    s->name.allocator = tag;
    s->name.ptr = nullptr;
    s->name.len = 0;
    s->name.res = 0;
    s->file.allocator = tag;
    s->file.ptr = nullptr;
    s->file.len = 0;
    s->file.res = 0;
    s->mapFile.allocator = tag;
    s->mapFile.ptr = nullptr;
    s->mapFile.len = 0;
    s->mapFile.res = 0;
}

/* a narrow buffer is released as the original's dtor does it inline: the reference byte before the buffer is 0 or 0xFF
 * (the block is freed from ptr - 1), otherwise the byte is decremented */
static void ReleaseNarrow(char *ptr)
{
    if (ptr == nullptr)
        return;
    unsigned char *rc = (unsigned char *)ptr - 1;
    if (*rc == 0 || *rc == 0xFF)
        util::Free(ptr - 1);
    else
        *rc = (unsigned char)(*rc - 1);
}

/* a wide buffer: the same with the reference byte at ptr - 1 (two bytes per character), the block is freed from ptr - 2 */
static void ReleaseWide(wchar_t *ptr)
{
    if (ptr == nullptr)
        return;
    unsigned char *rc = (unsigned char *)ptr - 1;
    if (*rc == 0 || *rc == 0xFF)
        util::Free((char *)ptr - 2);
    else
        *rc = (unsigned char)(*rc - 1);
}

/* 0x4CC170: the mapFile, then the file, then the name are released (each pointer and its len and res are zeroed) */
void CStateLobbyConnect::FreeSession(CLobbySession *s)
{
    ReleaseNarrow(s->mapFile.ptr);
    s->mapFile.ptr = nullptr;
    s->mapFile.len = 0;
    s->mapFile.res = 0;
    ReleaseNarrow(s->file.ptr);
    s->file.ptr = nullptr;
    s->file.len = 0;
    s->file.res = 0;
    ReleaseWide(s->name.ptr);
    s->name.ptr = nullptr;
    s->name.len = 0;
    s->name.res = 0;
}

/* 0x4CBF50: the sessions are made, a network object of an earlier screen is dropped, the errors are cleared, the game
 * settings are made when there are none, the session list pointer and the name limit are set, the names are set (the
 * narrow name to "", the wide name to a copy of the player's name), the dialog is opened and the cursor set. */
CStateLobbyConnect::CStateLobbyConnect(int)
{
    *(void **)this = (void *)CONNECT_VTABLE_BASE;
    for (int i = 0; i < SESSION_COUNT; i++)
        InitSession(&sessions[i]);
    *(void **)this = (void *)CONNECT_VTABLE;

    if (::game::net::CNetGame::Current() != nullptr) {
        void **vt = *(void ***)::game::net::CNetGame::Current();
        ((void (CC_THISCALL *)(void *, int))vt[0])(::game::net::CNetGame::Current(), 1);
        ::game::net::CNetGame::Current() = nullptr;
    }
    g_connectErrorShown = 0;
    g_connectErrorCode = 0;

    if (::game::CGameSettings::Current() == nullptr) {
        void *mem = game_new(CONNECT_SETTINGS_SIZE);
        ::game::CGameSettings::Current() = (mem != nullptr) ? new (mem) game::CGameSettings() : nullptr;
    }

    g_lobbySessions = (char **)((char *)this + 4 + SESSION_COUNT * sizeof(CLobbySession));
    g_connectNameLimit = 0xB;
    g_lobbySessionCount = 0;

    g_connectName.Assign("", 0);
    g_connectWideName.Assign(*g_playerNameW);

    Open();
    engine::IGfxEngine::Current()->SetCursorShape(true, 0);
}

/* 0x4CC210: the derived vtable is set, the dialog is closed, the sessions are released from the last to the first,
 * and the base vtable is set (the base class's destructor) */
CStateLobbyConnect::~CStateLobbyConnect()
{
    *(void **)this = (void *)CONNECT_VTABLE;
    engine::IGuiEngine::Current()->CloseDialog(CONNECT_DIALOG);
    for (int i = SESSION_COUNT - 1; i >= 0; i--)
        FreeSession(&sessions[i]);
    *(void **)this = (void *)CONNECT_VTABLE_BASE;
}

/* 0x4CCE40 */
void CStateLobbyConnect::Open()
{
    engine::IGuiEngine::Current()->OpenDialog(CONNECT_DIALOG, CONNECT_PROC);
}

/* 0x4CC280: the render clock and the net clock start on the first call. Every 3 s, when the time is due, the network
 * object is made and started: with none, a failed start is fatal (the object is dropped, the message 0x962 and the
 * multiplayer type menu are pushed, and the frame ends without a render); a start that reports an error (or an
 * existing object) plays the GUI sound 0x416 with the error code as its flag. Every 30 ms the screen is drawn; the
 * network object ticks. Always returns true. */
bool CStateLobbyConnect::Run()
{
    if (!(g_connectFlags & 1)) {
        g_connectFlags |= 1;
        g_connectRenderTime = timeGetTime();
    }
    if (!(g_connectFlags & 2)) {
        g_connectFlags |= 2;
        g_connectNetTime = timeGetTime() + CONNECT_SEARCH_START;
    }

    DWORD now = timeGetTime();
    if (g_connectNetTime + CONNECT_SEARCH_MS < now) {
        g_connectNetTime = timeGetTime();
        if (::game::net::CNetGame::Current() == nullptr) {
            void *mem = game_new(CONNECT_NET_SIZE);
            void *net = (mem != nullptr) ? CONNECT_NET_CTOR(mem, 1) : nullptr;
            ::game::net::CNetGame::Current() = static_cast<::game::net::CNetGame *>(net);
            if (!CONNECT_NET_START(net, 0, 0, 0, 0)) {
                /* fatal: the network object is dropped, the failure is traced, the message and the multiplayer type menu
                 * are pushed; the frame returns without a render */
                if (::game::net::CNetGame::Current() != nullptr) {
                    void **vt = *(void ***)::game::net::CNetGame::Current();
                    ((void (CC_THISCALL *)(void *, int))vt[0])(::game::net::CNetGame::Current(), 1);
                    ::game::net::CNetGame::Current() = nullptr;
                }
                g_connectErrorShown = 1;
                S4R_Trace(CONNECT_TEXT_TRACE_SEARCH);
                ::game::CGameStateHandler::PushState(STATE_MESSAGE, CONNECT_TEXT_ID);
                ::game::CGameStateHandler::PushState(STATE_MULTIPLAYER, 0);
                g_stateListChanged = 1;
                return true;
            }
        }
        S4R_PlayGuiSound(CONNECT_ERR_STARTUP, (int)g_connectErrorCode); /* 0x57d390: the original calls it by address */
    }

    now = timeGetTime();
    if (g_connectRenderTime + CONNECT_RENDER_MS < now) {
        g_connectRenderTime = timeGetTime();
        engine::IGuiEngine::Current()->RenderGui();
        engine::IGfxEngine::Current()->RenderFrame(false, false);
        engine::IGfxEngine::Current()->ShowFrame();
    }
    if (::game::net::CNetGame::Current() != nullptr)
        CONNECT_NET_TICK(::game::net::CNetGame::Current());
    return true;
}

}

/* hook entry points: the thiscall ones take the state in ECX; the bodies call the rebuilt members */
::game::states::lobby::CStateLobbyConnect *CC_THISCALL S4R_CStateLobbyConnect_ctor(::game::states::lobby::CStateLobbyConnect *self, int unused)
{
    return new (self) ::game::states::lobby::CStateLobbyConnect(unused);
}

::game::states::lobby::CStateLobbyConnect *CC_THISCALL S4R_CStateLobbyConnect_DeletingDtor(::game::states::lobby::CStateLobbyConnect *self, int flags)
{
    self->CStateLobbyConnect::~CStateLobbyConnect();
    if (flags & 1)
        util::Free(self);
    return self;
}

void CC_THISCALL S4R_CStateLobbyConnect_dtor(::game::states::lobby::CStateLobbyConnect *self)
{
    self->CStateLobbyConnect::~CStateLobbyConnect();
}

bool CC_THISCALL S4R_CStateLobbyConnect_Run(::game::states::lobby::CStateLobbyConnect *self)
{
    return self->CStateLobbyConnect::Run();
}

void CC_THISCALL S4R_CStateLobbyConnect_Open(::game::states::lobby::CStateLobbyConnect *self)
{
    self->CStateLobbyConnect::Open();
}

void CC_THISCALL S4R_CStateLobbyConnect_InitSession(::game::states::lobby::CLobbySession *s)
{
    CStateLobbyConnect::InitSession(s);
}

void CC_THISCALL S4R_CStateLobbyConnect_FreeSession(::game::states::lobby::CLobbySession *s)
{
    CStateLobbyConnect::FreeSession(s);
}
