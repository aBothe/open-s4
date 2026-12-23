/**
 * @file CStateLobbyLoadMP.cpp
 * @brief CStateLobbyLoadMP (0x8060 bytes, vtable 0x5D9554)
 * @details
 *   `src/game/states/lobby/CStateLobbyLoadMP.cpp` (+ `.hpp`)
 *   factory 0x4D1120, Run 0x4D1280, deleting dtor 0x4D1240, dtor body 0x4D1260, HandleEvent 0x4D1270 (hooked; a forwarder to 0x4CE550); ctor 0x4D1180 (Construct) rebuilt; slot 4 0x4D14C0 stays original
 *   The network lobby with a loaded map (STATE_NETGAME_LOBBY). The factory allocates 0x8060 bytes and runs the original ctor. Run: a frame at most every 30 ms with its own clock (0x7B76D4 / 0x7B76D8), then the network poll when a session exists. The body sets the LoadMP vtable and runs the GameSettings body (0x4CD690, original). HandleEvent passes the event to 0x4CE550.
 *   Checked against the listing: the hook bytes, the factory, Run, the dtors and the forwarder. Not run in the game: the network lobby is reached only through a network game, and the close path is not exercised here.
 */

/*
 * CStateLobbyLoadMP.cpp - CStateLobbyLoadMP, the network lobby with a loaded map (STATE_NETGAME_LOBBY). Rebuilt: the
 * factory 0x4D1120, Run 0x4D1280, body 0x4D1260, deleting dtor 0x4D1240, HandleEvent 0x4D1270 (a forwarder to 0x4CE550).
 * Rebuilt too: SetupSettings 0x4D1300. Not rebuilt: slot 4 0x4D14C0 (original code, called by address); the GameSettings ctor 0x4CD0A0,
 * body 0x4CD690 and HandleEvent 0x4CE550 are called through the boundary defines below.
 */
#include "s4.h"
#include "util/GameHeap.hpp"
#include "engine/IGuiEngine.hpp"
#include "engine/IGfxEngine.hpp"
#include "game/states/lobby/LobbyCommon.hpp"
#include "game/states/lobby/CStateLobbyLoadMP.hpp"
#include "game/CGameSettings.hpp"
#include "game/net/CNetGame.hpp"
#include "game/net/CGameHost.hpp"
#include "msvc6_string.h"
#include "StoreVtable.hpp"

using ::game::states::CGameState;
using ::game::states::lobby::CStateLobbyLoadMP;
using ::game::states::lobby::RunFrame;

#define LM_VTABLE       ((void *)0x005D9554)
#define g_lmFrameInit   GAME_VAR(uint8_t, 0x007B76D4) /* bit 0: the last render time is set (its own pair, not GameSettings') */
#define g_lmLastRender  GAME_VAR(DWORD, 0x007B76D8)

/* boundary: the GameSettings body (0x4CD690, ret 0), entered by the body of the LoadMP dtor with its ECX */
#define NET_GAME_TICK   ((void (CC_THISCALL *)(void *))0x0057C860) /* ret 0: CNetGame's per-frame poll */
/* boundary: the GameSettings ctor (0x4CD0A0, thiscall, ret 4, original), run first by the LoadMP ctor with the int */
#define GS_CTOR_BASE    ((void *(CC_THISCALL *)(void *, int))0x004CD0A0)
/* boundary of the LoadMP ctor (original code): the slot 4 fill 0x4D14C0 (thiscall, two stack arguments: the constant
 * 0x7B7618 and the title string; ret 8) */
#define LM_FILL        ((void (CC_THISCALL *)(void *, const void *, const msvc6::MsvcString *))0x004D14C0)
/* boundary: the GameSettings HandleEvent (0x4CE550, ret 4, original), which the LoadMP slot 2 forwards to */
#define GS_HANDLE_EVENT ((bool (CC_THISCALL *)(void *, const engine::CEvn_Event *))0x004CE550)

namespace game::states::lobby {

/* 0x4D1120: the factory (STATE_NETGAME_LOBBY): the object is allocated (game_new, 0x8060 bytes), the original ctor 0x4D1180
 * runs on it with the int, and its result is returned; a failed allocation returns null. */
CGameState *CC_CDECL CStateLobbyLoadMP::Create(int unused)
{
    void *mem = util::Alloc<CStateLobbyLoadMP>();
    if (mem == nullptr)
        return nullptr;
    return (CGameState *)static_cast<CStateLobbyLoadMP *>(mem)->Construct(unused);
}

/* 0x4D1300 (cdecl, no arguments; ret 0; reads no ecx): prepares the global settings for the lobby. When the settings' flag
 * +0x4A7 is clear: +0x4A6 = 1, the host address is 127.0.0.1 when the session's flag0C is clear, else the session host's
 * LocalAddress (0x57B320); it is stored at +0x2C, the 9 slot addresses (+0xA4) are cleared and the local slot (+0x4A5) gets it.
 * Then for each session player (+0x58, unsigned count): +0x1AC = 6 for the computer types 2 and 3, else 0. Without a loaded save
 * the type becomes 1; else the computer players take their name from the AI names (0x4CEDA0, copied into +0x380) and the other
 * players get the flag +0x1A0. With +0x4A6 set, a free-slot flag (+0x362) is set unless the slot is a computer of race 3.
 * Last: +0x249 = 0 and the flag +0x1A0 of the local slot = 0. The temporary name's buffer is released as the original does
 * (the count byte before the buffer; the block at buffer - 2 is freed when the count is 0 or 0xFF). */
void CStateLobbyLoadMP::SetupSettings()
{
    ::game::CGameSettings *g = ::game::CGameSettings::Current();
    if (g->m_4a7 == 0) {
        g->m_4a6 = 1;
        ::game::net::CNetGame *net = ::game::net::CNetGame::Current();
        uint32_t ip;
        if (net->flag0C == 0)
            ip = 0x0100007F;
        else
            ip = net->host->LocalAddress();
        g = ::game::CGameSettings::Current();
        g->m_hostAddress = (int)ip;
        for (int i = 0; i < 9; ++i)
            g->m_address[i] = 0;
        g->m_address[(int8_t)g->m_localPlayerIndex] = g->m_hostAddress;
    }
    for (unsigned i = 0; i < (unsigned)::game::CGameSettings::Current()->m_sessionPlayerCount; ++i) {
        g = ::game::CGameSettings::Current();
        const int type = g->m_playerType[i];
        const bool computer = (type == 2 || type == 3);
        g->m_1ac[i] = computer ? 6 : 0;
        if (g->m_isSavegame == 0) {
            g->m_playerType[i] = 1;
        } else if (computer) {
            msvc6::MsvcWString tmp;
            ::game::CGameSettings::AIPlayerName(&tmp, (int)i);
            g->m_playerName[i].Assign(tmp);
            /* release of tmp: the count byte in front of the buffer; a count of 0 or 0xFF frees buffer - 2 */
            uint8_t *base = reinterpret_cast<uint8_t *>(tmp.ptr);
            if (base != nullptr) {
                const uint8_t count = base[-1];
                if (count == 0 || count == 0xFF)
                    game_delete(base - 2);
                else
                    base[-1] = (uint8_t)(count - 1);
            }
            tmp.ptr = nullptr;
            tmp.len = 0;
            tmp.res = 0;
        } else {
            g->m_1a0[i] = 1;
        }
        if (g->m_4a6 != 0) {
            const int now = g->m_playerType[i];
            const bool nowComputer = (now == 2 || now == 3);
            if (!(nowComputer && g->m_race[i] == 3))
                g->m_isFreeSlot[i] = 1;
        }
    }
    g = ::game::CGameSettings::Current();
    g->m_249 = 0;
    g->m_1a0[(int8_t)g->m_localPlayerIndex] = 0;
}

/* 0x4D1180 (thiscall, one stack argument: the int; ret 4; returns this): the ctor. The original's SEH frame is not reproduced
 * (it only cleans up while a construction unwinds). Order of the listing: the GameSettings ctor 0x4CD0A0 with the int, the flag
 * at +0x805C = 0, the LoadMP vtable, SetupSettings (0x4D1300), the settings' map title (CGameSettings::GetMapTitle, rebuilt) into
 * a local string, 0x4D14C0 with the constant 0x7B7618 and that string, then the local string's buffer is released (the inlined
 * release of the library's string, ReleaseShared). */
CStateLobbyLoadMP *CStateLobbyLoadMP::Construct(int unused)
{
    GS_CTOR_BASE(this, unused);
    m_805C = 0;
    StoreVtable<0x005D9554>(this);
    SetupSettings();
    msvc6::MsvcString title;
    ::game::CGameSettings::Current()->GetMapTitle(&title);
    LM_FILL(this, (const void *)0x007B7618, &title);
    title.ReleaseShared();
    return this;
}

/* 0x4D1280: a frame at most every 30 ms (the RunFrame of LobbyCommon, with its own clock), then the network poll when a
 * session exists. Always returns true. No settings check (that is GameSettings' Run). */
bool CStateLobbyLoadMP::Run()
{
    RunFrame(g_lmFrameInit, g_lmLastRender);
    if (::game::net::CNetGame::Current() != nullptr)
        NET_GAME_TICK(::game::net::CNetGame::Current());
    return true;
}

}

/* hook entry point for 0x4D1180: the ctor, one stack argument (ret 4), returns this in eax */
CStateLobbyLoadMP *CC_THISCALL S4R_CStateLobbyLoadMP_Construct(CStateLobbyLoadMP *self, int unused)
{
    CStateLobbyLoadMP *r = self->Construct(unused);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x4D1260: the LoadMP vtable is set, then the GameSettings body runs (the original ends in a jump to it) */
void CC_THISCALL S4R_CStateLobbyLoadMP_dtor(CStateLobbyLoadMP *self)
{
    *(void **)self = LM_VTABLE;
    self->CStateLobbyGameSettings::DtorBody();
    /* a barrier keeps this a call followed by its own ret (the original ends in a jump); a tail jump through a pointer
     * is what checkrets cannot follow */
    S4R_NO_TAIL_JUMP();
}

/* 0x4D1240: the deleting dtor: the body, then the object is freed (game_delete, 0x5AFEF6) when flags bit 0 is set. Returns this. */
CStateLobbyLoadMP *CC_THISCALL S4R_CStateLobbyLoadMP_DeletingDtor(CStateLobbyLoadMP *self, int flags)
{
    S4R_CStateLobbyLoadMP_dtor(self);
    if (flags & 1)
        util::Free(self);
    return self;
}

/* 0x4D1270: the event is passed on to the GameSettings HandleEvent (0x4CE550) with the same ECX; its result is returned */
bool CC_THISCALL S4R_CStateLobbyLoadMP_HandleEvent(CStateLobbyLoadMP *self, const engine::CEvn_Event *ev)
{
    bool handled = GS_HANDLE_EVENT(self, ev);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk returns with its own ret 4 */
    return handled;
}

/* hook entry point: a qualified call, so the rebuilt Run is used for this class */
bool CC_THISCALL S4R_CStateLobbyLoadMP_Run(CStateLobbyLoadMP *self) { return self->CStateLobbyLoadMP::Run(); }

/* hook entry point for 0x4D1300: cdecl, no arguments, no result */
void CC_CDECL S4R_CStateLobbyLoadMP_SetupSettings(void)
{
    CStateLobbyLoadMP::SetupSettings();
    S4R_NO_TAIL_JUMP();
}
