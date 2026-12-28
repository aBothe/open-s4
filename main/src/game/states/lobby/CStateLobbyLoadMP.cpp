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
 * body 0x4CD690 is called through the boundary define below; HandleEvent 0x4CE550 is rebuilt.
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "game/states/StateFactories.hpp"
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

#define LM_VTABLE       ((void *)EXE_ADDRESS(0x005D9554))

/* boundary: the GameSettings body (0x4CD690, ret 0), entered by the body of the LoadMP dtor with its ECX */
#define NET_GAME_TICK   S4R_CNetGame_Poll /* 0x57C860: CNetGame's per-frame poll (ret 0) */
/* boundary: the GameSettings ctor (0x4CD0A0, thiscall, ret 4, original), run first by the LoadMP ctor with the int */
#define GS_CTOR_BASE    ((void *(CC_THISCALL *)(void *, int))EXE_ADDRESS(0x004CD0A0))
/* 0x5394C0 (cdecl, no arguments; RedrawDialog, rebuilt and hooked; called by address): the step run after the map record is
 * filled (name by its place) */
#define LobbyLoadStep ((void (CC_CDECL *)(void))EXE_ADDRESS(0x005394C0))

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
 * +0x4A7 is clear: +0x4A6 = 1, the host address is 127.0.0.1 when the session's usesNetwork is clear, else the session host's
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
        g->isHost = 1;
        ::game::net::CNetGame *net = ::game::net::CNetGame::Current();
        uint32_t ip;
        if (net->usesNetwork == 0)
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
        if (g->isHost != 0) {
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
    StoreVtable(this, reinterpret_cast<const void *>(EXE_ADDRESS(0x005D9554)));
    SetupSettings();
    msvc6::MsvcString title;
    ::game::CGameSettings::Current()->GetMapTitle(&title);
    FillMapRecord(reinterpret_cast<Record *>(EXE_ADDRESS(0x007B7618)), &title);
    title.ReleaseShared();
    return this;
}

/* 0x4D14C0 (thiscall, two stack arguments: the record and the map title; ret 8): the slot 4 fill of the LoadMP state, called by
 * the ctor with the constant record 0x7B7618 and the title. FillRecord (0x4D0EF0) fills the record first. Then the flags of the
 * record (+0x048, +0x058, +0x059, +0x0A8, +0x0A9) are set; the flag at +0 of every record of the array (the count is the session
 * player count of the settings) is 1, and the record of the local player's index is 0. When the byte +0x41C4 of this object is
 * set, the first byte of that record's m_text34 (the record's +0x34) is set to 1. The host's address text (CNetGame::AddressText,
 * 0x4CA690) goes to a local string; m_text24 takes it: shared with the local string (its buffer count byte below 0xFE, the whole
 * length), otherwise a copy into a grown buffer. The local string is released, then vtable slot 3 runs with 1, and the code at
 * 0x5394C0 (no arguments, not rebuilt) runs.
 * Not reproduced: the unwinding of the local string (the SEH frame). The self-assign branch of the copy cannot be taken, since the
 * local string is a stack object and never the record's string. Three dwords of the listing are zeroed locals that are never read. */
void CStateLobbyLoadMP::FillMapRecord(Record *rec, const msvc6::MsvcString *title)
{
    FillRecord(rec, title);
    rec->m_0a9 = 1;
    rec->m_0a8 = 0;
    rec->m_059 = 1;
    rec->m_058 = 1;
    rec->m_048 = 1;

    ::game::CGameSettings *settings = ::game::CGameSettings::Current();
    uint32_t count = (uint32_t)settings->m_sessionPlayerCount;
    for (uint32_t i = 0; i < count; i++)
        rec->m_list[i].m_flag000 = 1;

    int sel = (int8_t)settings->m_localPlayerIndex;
    rec->m_list[sel].m_flag000 = 0;
    if (m_41c4 != 0)
        m_records[sel].m_text34.allocator = 1; /* the byte at the record's +0x34 (the first byte of m_text34) */

    msvc6::MsvcString text;
    ::game::net::CNetGame::Current()->AddressText(&text, (unsigned)settings->m_hostAddress);
    unsigned n = text.len;
    if (MSVCP60_npos < n)
        n = MSVCP60_npos;
    const char *src = text.CStr();
    if (n != 0 && n == text.len && (uint8_t)src[-1] < 0xFE) {
        rec->m_text24.ReleaseShared();
        rec->m_text24.ptr = const_cast<char *>(src);
        rec->m_text24.len = text.len;
        rec->m_text24.res = text.res;
        ((uint8_t *)src)[-1]++;
    } else if (MSVCP60_Grow(&rec->m_text24, n, true)) {
        memcpy(rec->m_text24.ptr, src, n);
        rec->m_text24.len = n;
        rec->m_text24.ptr[n] = '\0';
    }
    text.ReleaseShared();

    void **vt = *(void ***)this;
    ((void (CC_THISCALL *)(void *, int))vt[3])(this, 1);
    LobbyLoadStep();
}

/* 0x4D1280: a frame at most every 30 ms (the RunFrame of LobbyCommon, with its own clock), then the network poll when a
 * session exists. Always returns true. No settings check (that is GameSettings' Run). */
bool CStateLobbyLoadMP::Run()
{
    RunFrame(CStateLobbyLoadMP::FrameInit(), CStateLobbyLoadMP::LastRender());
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
    bool handled = self->CStateLobbyGameSettings::HandleEvent(ev);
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

/* hook entry point for 0x4D14C0: thiscall, two stack arguments (ret 8), no result */
void CC_THISCALL S4R_CStateLobbyLoadMP_FillMapRecord(CStateLobbyLoadMP *self, CStateLobbyLoadMP::Record *rec, const msvc6::MsvcString *title)
{
    self->FillMapRecord(rec, title);
    S4R_NO_TAIL_JUMP();
}
