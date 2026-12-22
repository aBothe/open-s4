/**
 * @file CStateLobbyLoadMP.cpp
 * @brief CStateLobbyLoadMP (0x8060 bytes, vtable 0x5D9554)
 * @details
 *   `src/game/states/lobby/CStateLobbyLoadMP.cpp` (+ `.hpp`)
 *   factory 0x4D1120, Run 0x4D1280, deleting dtor 0x4D1240, dtor body 0x4D1260, HandleEvent 0x4D1270 (hooked; a forwarder to 0x4CE550); ctor 0x4D1180 and slot 4 0x4D14C0 stay original
 *   The network lobby with a loaded map (STATE_NETGAME_LOBBY). The factory allocates 0x8060 bytes and runs the original ctor. Run: a frame at most every 30 ms with its own clock (0x7B76D4 / 0x7B76D8), then the network poll when a session exists. The body sets the LoadMP vtable and runs the GameSettings body (0x4CD690, original). HandleEvent passes the event to 0x4CE550.
 *   Checked against the listing: the hook bytes, the factory, Run, the dtors and the forwarder. Not run in the game: the network lobby is reached only through a network game, and the close path is not exercised here.
 */

/*
 * CStateLobbyLoadMP.cpp - CStateLobbyLoadMP, the network lobby with a loaded map (STATE_NETGAME_LOBBY). Rebuilt: the
 * factory 0x4D1120, Run 0x4D1280, body 0x4D1260, deleting dtor 0x4D1240, HandleEvent 0x4D1270 (a forwarder to 0x4CE550).
 * Not rebuilt: the ctor 0x4D1180 and slot 4 0x4D14C0 (original code, called by address); the GameSettings ctor 0x4CD0A0,
 * body 0x4CD690 and HandleEvent 0x4CE550 are called through the boundary defines below.
 */
#include "s4.h"
#include "util/GameHeap.hpp"
#include "engine/IGuiEngine.hpp"
#include "engine/IGfxEngine.hpp"
#include "game/states/lobby/LobbyCommon.hpp"
#include "game/states/lobby/CStateLobbyLoadMP.hpp"

using ::game::states::CGameState;
using ::game::states::lobby::CStateLobbyLoadMP;
using ::game::states::lobby::RunFrame;

#define LM_VTABLE       ((void *)0x005D9554)
#define g_lmFrameInit   GAME_VAR(uint8_t, 0x007B76D4) /* bit 0: the last render time is set (its own pair, not GameSettings') */
#define g_lmLastRender  GAME_VAR(DWORD, 0x007B76D8)

/* boundary: the GameSettings body (0x4CD690, ret 0), entered by the body of the LoadMP dtor with its ECX */
#define GS_DTOR_BODY    ((void (CC_THISCALL *)(void *))0x004CD690)
#define NET_GAME_TICK   ((void (CC_THISCALL *)(void *))0x0057C860) /* ret 0: CNetGame's per-frame poll */
/* boundary: the LoadMP ctor (0x4D1180, ret 4, original), run by the factory on the new object with the int */
#define LM_CTOR         ((void *(CC_THISCALL *)(void *, int))0x004D1180)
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
    return (CGameState *)LM_CTOR(mem, unused);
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

/* 0x4D1260: the LoadMP vtable is set, then the GameSettings body runs (the original ends in a jump to it) */
void CC_THISCALL S4R_CStateLobbyLoadMP_dtor(CStateLobbyLoadMP *self)
{
    *(void **)self = LM_VTABLE;
    GS_DTOR_BODY(self);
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
