/* game/states/lobby/CStateLobbyConnect.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSTATELOBBYCONNECT_HPP
#define S4R_CSTATELOBBYCONNECT_HPP

#include "game/LobbyScreenState.hpp"
#include <stddef.h>
#include "msvc6.h"
#include "game/states/CGameState.hpp"
#include "game/states/lobby/CLobbySession.hpp"

/* The lobby connect screen (dialog 2): factory 0x4CBEF0 (the state, 0x5F4 bytes, vtable 0x5D9374), ctor 0x4CBF50,
 * deleting dtor 0x4CC110, dtor body 0x4CC210, Run 0x4CC280, Open 0x4CCE40, HandleEvent 0x4CC4A0 (slot 2 of the vtable
 * 0x5D9374; rebuilt in CStateLobbyConnect_HandleEvent.cpp). The state keeps a list of 20 sessions (0x48 bytes each, from +0x04).
 * The list's end (+0x5A4) is the pointer g_lobbySessions. */
namespace game::states::lobby {

static_assert(sizeof(msvc6::MsvcWString) == 0x10, "MsvcWString is the 16-byte std::wstring header");

class CStateLobbyConnect final : public ::game::states::CGameState {
public:

    static msvc6::MsvcString &Name() { return ::game::LobbyScreenState::Instance().connectName; } /* the narrow name (set to "" by the ctor) */
    static msvc6::MsvcWString &WideName() { return ::game::LobbyScreenState::Instance().connectWideName; } /* the wide name (a copy of the player's name, see the ctor) */


    static uint8_t &Flags() { return ::game::LobbyScreenState::Instance().connectFlags; } /* bit 0: the render clock is set, bit 1: the net clock is set */
    static DWORD &RenderTime() { return reinterpret_cast<DWORD &>(::game::LobbyScreenState::Instance().connectRenderTime); } /* the last frame (timeGetTime) */
    static DWORD &NetTime() { return reinterpret_cast<DWORD &>(::game::LobbyScreenState::Instance().connectNetTime); } /* the last network start (timeGetTime, minus 6 s at the start) */
    static unsigned &ErrorCode() { return reinterpret_cast<unsigned &>(::game::LobbyScreenState::Instance().connectErrorCode); } /* the code of the last network error */
    static uint8_t &ErrorShown() { return ::game::LobbyScreenState::Instance().connectErrorShown; } /* 1: an error is shown */
    static int &NameLimit() { return reinterpret_cast<int &>(::game::LobbyScreenState::Instance().connectNameLimit); } /* 11: set by the ctor; its reader is not in this file */
    static int &SessionCount() { return reinterpret_cast<int &>(::game::LobbyScreenState::Instance().connectSessionCount); }
    static char **&Sessions() { return reinterpret_cast<char ** &>(::game::LobbyScreenState::Instance().connectSessions); } /* the session list (its end is +0x5A4 of the state) */
    static int &Scroll() { static int value{}; return value; } /* 0xA0A538 */
    /* 0x7B75E0: one dword between SessionCount and Sessions; its reader is not identified. SetScrollTarget stores Scroll() plus its argument here. */
    static int &ScrollTarget() { return reinterpret_cast<int &>(::game::LobbyScreenState::Instance().connectScrollTarget); }

    static const int SESSION_COUNT = 20;   /* the array of 0x5A0 bytes at +0x04 (the ctor: 0x14 elements of 0x48) */
    explicit CStateLobbyConnect(int unused);   /* 0x4cbf50 (the factory passes one unused int) */
    ~CStateLobbyConnect() override;            /* 0x4cc210 (deleting: 0x4cc110) */
    bool Run() override;                       /* 0x4cc280 */
    bool HandleEvent(const engine::CEvn_Event *event) override; /* 0x4cc4a0: the keys and the join, create, search and back commands */
    CStateLobbyConnect *AsLobbyConnect() override { return this; }
    void Open();                               /* 0x4cce40: OpenDialog(2, 0x5335F0) */
    /* the cases 0x3C (join the session of the clicked row) and 0x72 (close the error, reopen) of HandleEvent, split out in
       CStateLobbyConnect_HandleEvent.cpp: no original address of their own */
    void JoinSession();
    void CloseErrorAndReopen();
    /* 0x532DE0 (cdecl, one argument; ret 0; no result): ScrollTarget = offset + Scroll(), GUI sound 2, then the event 0x3C is sent
       to the event engine. A static member: the original takes no object. */
    static void SetScrollTarget(int offset);
    /* 0x5332E0 (cdecl, no arguments; ret 0): when there is a session list, the two name fields of dialog 2 (0x908 the wide name,
       0x909 the narrow name) are set and the session rows are filled (0x532E70). */
    static void RefreshDialog();
    /* 0x57d0e0 (cdecl, no arguments; ret 0; no result): when the running state is this screen, the session list is rebuilt from
       the game host's second list (one record per node, see SListBRecord.hpp): session i and its pointer at tail[i], then
       SessionCount and Sessions are set and RefreshDialog runs. The original has no bound of 20 sessions; kept. */
    static void RebuildSessionList();
    static ::game::states::CGameState *CC_CDECL Create(int unused); /* 0x4cbef0 */

    static void InitSession(CLobbySession *s);  /* 0x4cc130: the element ctor (ecx = the session, ret) */
    static void FreeSession(CLobbySession *s);  /* 0x4cc170: the element dtor (ecx = the session, ret) */

    CLobbySession sessions[SESSION_COUNT];     /* +0x04 */
    uint8_t       tail[0x50];                  /* +0x5A4: g_lobbySessions points here; no code of this file reads it */
};
static_assert(sizeof(CStateLobbyConnect) == 0x5F4, "CStateLobbyConnect is the 0x5F4-byte object of the factory");
}

/* hook entry points (original addresses in the comments); the thiscall ones take the state in ECX */
::game::states::lobby::CStateLobbyConnect *CC_THISCALL S4R_CStateLobbyConnect_ctor(::game::states::lobby::CStateLobbyConnect *self, int unused); /* 0x4cbf50 */
::game::states::lobby::CStateLobbyConnect *CC_THISCALL S4R_CStateLobbyConnect_DeletingDtor(::game::states::lobby::CStateLobbyConnect *self, int flags); /* 0x4cc110 */
void CC_THISCALL S4R_CStateLobbyConnect_dtor(::game::states::lobby::CStateLobbyConnect *self);                   /* 0x4cc210 */
bool CC_THISCALL S4R_CStateLobbyConnect_Run(::game::states::lobby::CStateLobbyConnect *self);                    /* 0x4cc280 */
bool CC_THISCALL S4R_CStateLobbyConnect_HandleEvent(::game::states::lobby::CStateLobbyConnect *self, const engine::CEvn_Event *event); /* 0x4cc4a0 */
void CC_THISCALL S4R_CStateLobbyConnect_Open(::game::states::lobby::CStateLobbyConnect *self);                    /* 0x4cce40 */
void CC_THISCALL S4R_CStateLobbyConnect_InitSession(::game::states::lobby::CLobbySession *s);                     /* 0x4cc130 */
void CC_THISCALL S4R_CStateLobbyConnect_FreeSession(::game::states::lobby::CLobbySession *s);                     /* 0x4cc170 */
void CC_CDECL S4R_CStateLobbyConnect_SetScrollTarget(int offset);                                                /* 0x532de0 */
void CC_CDECL S4R_CStateLobbyConnect_RefreshDialog();                                                            /* 0x5332e0 */
void CC_CDECL S4R_CStateLobbyConnect_RebuildSessionList();                                                       /* 0x57d0e0 */
bool CC_CDECL S4R_CStateLobbyConnect_DialogProc(int event, int ctrl, int param);                                 /* 0x5335f0: GuiDialogProc of dialog 2 */

#endif
