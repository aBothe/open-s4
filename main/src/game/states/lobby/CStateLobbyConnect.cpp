/**
 * @file CStateLobbyConnect.cpp
 * @brief CStateLobbyConnect (0x5F4 bytes, vtable 0x5D9374)
 * @details
 *   `src/game/states/lobby/CStateLobbyConnect.cpp` (+ `.hpp`)
 *   factory 0x4CBEF0, ctor 0x4CBF50, deleting dtor 0x4CC110, dtor 0x4CC210, session element ctor 0x4CC130 and dtor 0x4CC170, Run 0x4CC280, Open 0x4CCE40
 *   The lobby connect screen (dialog 2): every 3 s the network is started (at once the first time). A failed start shows message 0x962 and goes back to the multiplayer type menu; a start that reports an error plays GUI sound 0x416. HandleEvent 0x4CC4A0 (the keys and the join, create and search commands) is in CStateLobbyConnect_HandleEvent.cpp.
 *   Checked against the listing: the eight rebuilt functions and their hook bytes. Run in the game: the screen (Multiplayer, then icon c) is byte-identical to the original; the net start and the failure path in Run were not exercised.
 */

/*
 * CStateLobbyConnect.cpp - CStateLobbyConnect, the lobby connect screen (dialog 2). Rebuilt: the factory 0x4CBEF0, the
 * ctor 0x4CBF50, the deleting dtor 0x4CC110, the dtor body 0x4CC210, the element ctor 0x4CC130 and dtor 0x4CC170,
 * Run 0x4CC280 and Open 0x4CCE40 (original addresses). HandleEvent 0x4CC4A0 is in CStateLobbyConnect_HandleEvent.cpp.
 * Original code called by address (boundary): the CNetGame ctor 0x57C6B0 and start 0x57C730 (hooked elsewhere), the
 * net tick 0x57C860, the GUI sound 0x57D390 (S4R_PlayGuiSound, hooked elsewhere), the trace S4R_Trace 0x4F69B0, the allocator
 * 0x5B0242 / 0x5AFEF6, the CGameSettings ctor 0x4ED920 (hooked elsewhere; the object is made by placement new here),
 * the GUI, GFX, event and MSVCP60 imports. The dialog procedure 0x5335F0 is rebuilt at the end of this file.
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "config/CConfigManager.hpp"
#include "util/GameHeap.hpp"
#include "engine/IGuiEngine.hpp"
#include "engine/IGfxEngine.hpp"
#include "engine/IEventEngine.hpp"
#include "game/CGameSettings.hpp"
#include "game/CGameStateHandler.hpp"
#include "game/StateList.hpp"
#include "game/states/lobby/CStateLobbyConnect.hpp"
#include "game/net/CNetGame.hpp"
#include "game/states/lobby/CLobbySession.hpp"
#include "game/states/CStateMessageBox.hpp"
#include "game/states/lobby/CStateLobbyMultiplayerType.hpp"
#include "game/states/MenuStateCommon.hpp"
#include "game/GuiRefresh.hpp"
#include "msvc6_crt.h"

using ::game::states::CGameState;
using ::game::states::lobby::CLobbySession;
using ::game::states::lobby::CStateLobbyConnect;

#define CONNECT_VTABLE_BASE   EXE_ADDRESS(0x005D816C)  /* CGameState's vtable, set by the ctor and the dtor */
#define CONNECT_VTABLE        EXE_ADDRESS(0x005D9374)  /* this state's vtable */
#define CONNECT_DIALOG        2           /* OpenDialog(2, proc) in Open, CloseDialog(2) in the dtor */
#define CONNECT_TEXT_ID       0x962       /* the message text of the failed network start */
#define CONNECT_ERR_STARTUP   0x416       /* the error report id of a network start or check failure */
#define CONNECT_NET_SIZE      0x18        /* CNetGame object size (game_new(0x18) of the callers) */
#define CONNECT_SETTINGS_SIZE 0x4C4       /* CGameSettings object size (0x4C4 bytes) */
#define CONNECT_SEARCH_MS     3000        /* the network start is retried every 3 s (0xBB8) */
#define CONNECT_SEARCH_START  (-6000)     /* the first retry is due at once: the clock starts 6 s back (0x1770) */
#define CONNECT_RENDER_MS     30          /* the screen is drawn at most every 30 ms (0x1E) */
#define CONNECT_NET_CTOR(mem, flag) S4R_CNetGame_ctor(reinterpret_cast<game::net::CNetGame *>(mem), (flag) != 0)
#define CONNECT_NET_START(net, a, b, c, d) S4R_CNetGame_Start(reinterpret_cast<game::net::CNetGame *>(net), (a) != 0, (b), (c), nullptr)
#define CONNECT_NET_TICK(net) S4R_CNetGame_Poll(net) /* 0x57C860, per frame */
#define CONNECT_TEXT_TRACE_SEARCH "GameHost: Unrecoverable network error while starting network for Game Search!" /* 0x65253C */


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
    CStateLobbyConnect::ErrorShown() = 0;
    CStateLobbyConnect::ErrorCode() = 0;

    if (::game::CGameSettings::Current() == nullptr) {
        void *mem = game_new(CONNECT_SETTINGS_SIZE);
        ::game::CGameSettings::Current() = (mem != nullptr) ? new (mem) game::CGameSettings() : nullptr;
    }

    ::game::states::lobby::CStateLobbyConnect::Sessions() = (char **)((char *)this + 4 + SESSION_COUNT * sizeof(CLobbySession));
    CStateLobbyConnect::NameLimit() = 0xB;
    ::game::states::lobby::CStateLobbyConnect::SessionCount() = 0;

    CStateLobbyConnect::Name().Assign("", 0);
    CStateLobbyConnect::WideName().Assign(*config::CConfigManager::PlayerNameW());

    Open();
    engine::IGfxEngine::Current()->SetCursorShape(true, engine::CursorShape::Arrow);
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
    engine::IGuiEngine::Current()->OpenDialog(CONNECT_DIALOG, S4R_CStateLobbyConnect_DialogProc);
}

/* 0x4CC280: the render clock and the net clock start on the first call. Every 3 s, when the time is due, the network
 * object is made and started: with none, a failed start is fatal (the object is dropped, the message 0x962 and the
 * multiplayer type menu are pushed, and the frame ends without a render); a start that reports an error (or an
 * existing object) plays the GUI sound 0x416 with the error code as its flag. Every 30 ms the screen is drawn; the
 * network object ticks. Always returns true. */
bool CStateLobbyConnect::Run()
{
    if (!(CStateLobbyConnect::Flags() & 1)) {
        CStateLobbyConnect::Flags() |= 1;
        CStateLobbyConnect::RenderTime() = timeGetTime();
    }
    if (!(CStateLobbyConnect::Flags() & 2)) {
        CStateLobbyConnect::Flags() |= 2;
        CStateLobbyConnect::NetTime() = timeGetTime() + CONNECT_SEARCH_START;
    }

    DWORD now = timeGetTime();
    if (CStateLobbyConnect::NetTime() + CONNECT_SEARCH_MS < now) {
        CStateLobbyConnect::NetTime() = timeGetTime();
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
                CStateLobbyConnect::ErrorShown() = 1;
                S4R_Trace(CONNECT_TEXT_TRACE_SEARCH);
                ::game::CGameStateHandler::PushState(&::game::states::menus::CStateMessageBox::Create, CONNECT_TEXT_ID);
                ::game::CGameStateHandler::PushState(&::game::states::lobby::CStateLobbyMultiplayerType::Create, 0);
                ::game::CGameStateHandler::StateListChanged() = 1;
                return true;
            }
        }
        S4R_PlayGuiSound(CONNECT_ERR_STARTUP, (int)CStateLobbyConnect::ErrorCode()); /* 0x57d390: the original calls it by address */
    }

    now = timeGetTime();
    if (CStateLobbyConnect::RenderTime() + CONNECT_RENDER_MS < now) {
        CStateLobbyConnect::RenderTime() = timeGetTime();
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

/* 0x532DE0 (cdecl, one argument; ret 0): the original's EH frame guards only the local event, whose constructor is inline and
   whose destructor the listing never calls, so the port has no unwind action. The event's extra word is the event engine's
   current handle (the inline constructor of engine::CEvn_Event), as the listing's *(engine+0x18) read shows. */
void CStateLobbyConnect::SetScrollTarget(int offset)
{
    ScrollTarget() = offset + Scroll();
    S4R_GuiSound(2);
    engine::CEvn_Event ev(0x3C, 0, 0);
    engine::IEventEngine::Current()->SendAMessage(ev);
}

void CC_CDECL S4R_CStateLobbyConnect_SetScrollTarget(int offset)
{
    CStateLobbyConnect::SetScrollTarget(offset);
}

/* 0x5332E0 (cdecl, no arguments; ret 0). The original also builds an empty std::string through temporaries under its EH frame and
   erases it at the end; that inlined string code has no visible effect (as in 0x532E70). */
void CStateLobbyConnect::RefreshDialog()
{
    if (Sessions() != nullptr) {
        char buf[0x100];
        const wchar_t *wide = WideName().ptr;
        crt_wcstombs(buf, wide != nullptr ? wide : MsvcWString_Nullstr, sizeof buf);
        engine::IGuiEngine::Current()->SetText(2, 0x908, buf);
        const char *narrow = Name().ptr;
        engine::IGuiEngine::Current()->SetText(2, 0x909, narrow != nullptr ? narrow : MsvcString_Nullstr);
        S4R_UpdateLobbyList();
    }
}

void CC_CDECL S4R_CStateLobbyConnect_RefreshDialog()
{
    CStateLobbyConnect::RefreshDialog();
    S4R_NO_TAIL_JUMP();
}

/* a button of the lobby connect screen: GUI sound 2, then the command goes to the event engine */
static void LobbyButtonCommand(unsigned cmd)
{
    S4R_GuiSound(2);
    S4R_SendCommand(cmd);
}

/* the list scrolls by one session: the offset changes, GUI sound 2, the session rows are filled (0x532E70) */
static void LobbyScrollBy(int step)
{
    CStateLobbyConnect::Scroll() += step;
    S4R_GuiSound(2);
    S4R_UpdateLobbyList();
}

/* event 2 of the dialog procedure. ctrl 0x908: the wide name is the text of control 0x908 converted from narrow characters
 * (the original's NUL at the 32nd wide character, then its length); no sound. ctrl 0x909: GUI sound 2, the narrow name is
 * the text of control 0x909. Other controls do nothing. The text of the dialog is null: nothing is set. */
static void LobbyNameFromText(int ctrl)
{
    if (ctrl == 0x908) {
        const char *text = engine::IGuiEngine::Current()->GetText(2, 0x908);
        if (text == nullptr)
            return;
        wchar_t wide[0x100];
        crt_mbstowcs(wide, text, 0x100);
        wide[31] = 0;
        CStateLobbyConnect::WideName().Assign(wide, (unsigned)crt_wcslen(wide));
    } else if (ctrl == 0x909) {
        S4R_GuiSound(2);
        const char *text = engine::IGuiEngine::Current()->GetText(2, 0x909);
        if (text == nullptr)
            return;
        CStateLobbyConnect::Name().Assign(text);
    }
}

/* event 3 of the dialog procedure: the buttons of the screen by control id (0x8E1 to 0x907) */
static void LobbyButton(int ctrl)
{
    switch (ctrl) {
    case 0x8E1:
        LobbyButtonCommand(0x3A);
        break;
    case 0x8E4:
        LobbyButtonCommand(0x3E);
        break;
    case 0x8E5: case 0x8E6: case 0x8E7: case 0x8E8:
    case 0x8E9: case 0x8EA: case 0x8EB: case 0x8EC:
        CStateLobbyConnect::SetScrollTarget(ctrl - 0x8E5);
        break;
    case 0x905: /* up: one session less when the list is not at its top */
        if (CStateLobbyConnect::Scroll() > 0)
            LobbyScrollBy(-1);
        break;
    case 0x906: /* down: one session more while eight sessions are still below the top */
        if (CStateLobbyConnect::Scroll() + 8 < CStateLobbyConnect::SessionCount())
            LobbyScrollBy(1);
        break;
    case 0x907:
        LobbyButtonCommand(0x3D);
        break;
    default:
        break;
    }
}

/* 0x5335F0 (GuiDialogProc of dialog 2, the lobby connect screen; cdecl, three arguments: event, ctrl, param; ret; returns al).
 * Without the event engine it returns false. Events: 0 the texts (0x533530 and the session list's RefreshDialog 0x5332E0);
 * 1 GuiSound 1 when bit 16 of param is set, else 0; 2 the name fields (LobbyNameFromText); 3 the buttons (LobbyButton);
 * 8 the tooltip is the text of param, -1 is blank; 10 the mouse wheel in the high word of ctrl: > 0 scrolls up, < 0 down
 * (the same steps as the buttons 0x905 and 0x906). Every other event returns true with nothing done. */
bool CC_CDECL S4R_CStateLobbyConnect_DialogProc(int event, int ctrl, int param)
{
    if (engine::IEventEngine::Current() == NULL)
        return false;
    switch (event) {
    case 0:
        S4R_RefreshDialog2Edits();
        CStateLobbyConnect::RefreshDialog();
        break;
    case 1:
        S4R_GuiSound((((unsigned)param >> 16) & 1) != 0 ? 1 : 0);
        break;
    case 2:
        LobbyNameFromText(ctrl & 0xFFFF);
        break;
    case 3:
        LobbyButton(ctrl & 0xFFFF);
        break;
    case 8:
        SetTooltip(param);
        break;
    case 10: {
        const int16_t wheel = (int16_t)((unsigned)ctrl >> 16);
        if (wheel > 0) {
            if (CStateLobbyConnect::Scroll() > 0)
                LobbyScrollBy(-1);
        } else if (wheel < 0) {
            if (CStateLobbyConnect::Scroll() + 8 < CStateLobbyConnect::SessionCount())
                LobbyScrollBy(1);
        }
        break;
    }
    default:
        break;
    }
    return true;
}
