/* game/states/lobby/CStateLobbyLoadMP.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSTATELOBBYLOADMP_HPP
#define S4R_CSTATELOBBYLOADMP_HPP

#include "game/LobbyScreenState.hpp"
#include "msvc6.h"
#include "game/states/lobby/CStateLobbyGameSettings.hpp"

/* The network lobby with a loaded map (STATE_NETGAME_LOBBY, factory 0x4D1120): vtable 0x5D9554 (slot 0 deleting dtor
 * 0x4D1240, slot 1 Run 0x4D1280, slot 2 HandleEvent 0x4D1270 (ret 4, forwards to GameSettings 0x4CE550), slot 3 0x4CDB60
 * (inherited from GameSettings), slot 4 0x4D14C0 (ret 8, not decoded)). The factory allocates 0x8060 bytes and runs the
 * ctor 0x4D1180 (ret 4, SEH prologue; it calls the GameSettings ctor 0x4CD0A0, stores 0 at +0x805C, sets its vtable,
 * and calls 0x4D1300, 0x4EFF30 and 0x4D14C0; not decoded past the first calls). The dtor body 0x4D1260 sets the vtable
 * 0x5D9554 and then runs the GameSettings body 0x4CD690 (original). The base class is GameSettings: the ctor and the
 * dtor call its code; the RTTI base list was not read.
 *
 * Rebuilt here: the factory 0x4D1120, the ctor 0x4D1180 (Construct), Run 0x4D1280, the body 0x4D1260, the deleting dtor 0x4D1240 and HandleEvent 0x4D1270
 * (a forwarder to 0x4CE550), and SetupSettings 0x4D1300. Still original: slot 4 0x4D14C0 (called by address from the ctor). */
namespace game::states::lobby {
class CStateLobbyLoadMP : public CStateLobbyGameSettings {
public:

    static uint8_t &FrameInit() { return ::game::LobbyScreenState::Instance().loadFrameInit; } /* bit 0: the last render time is set (its own pair, not GameSettings') */
    static DWORD &LastRender() { return reinterpret_cast<DWORD &>(::game::LobbyScreenState::Instance().loadLastRender); }

    static ::game::states::CGameState *CC_CDECL Create(int unused); /* 0x4d1120 */
    bool Run() override;                     /* 0x4d1280 */
    /* 0x4d1180 (thiscall, one stack argument: the int; ret 4; returns this): the ctor (the SEH frame is not reproduced) */
    CStateLobbyLoadMP *Construct(int unused);
    /* 0x4d1300 (cdecl, no arguments; ret 0; reads no ecx): the global settings' player table for the lobby (see the cpp) */
    static void CC_CDECL SetupSettings();
    /* 0x4d14c0 (thiscall, two stack arguments: the record and the map title; ret 8): the slot 4 fill (see the cpp) */
    void FillMapRecord(Record *rec, const msvc6::MsvcString *title);

protected:
    uint8_t m_805C;                          /* +0x805C: set to 0 by the ctor (0x4D11B3) */
    uint8_t m_pad805D[3];
};
static_assert(sizeof(CStateLobbyLoadMP) == 0x8060, "CStateLobbyLoadMP is 0x8060 bytes (factory 0x4D1120)");
}

/* hook entry points (original addresses in the comments); the thiscall ones take the state in ECX */
bool CC_THISCALL S4R_CStateLobbyLoadMP_Run(::game::states::lobby::CStateLobbyLoadMP *self);                /* 0x4d1280 */
void CC_THISCALL S4R_CStateLobbyLoadMP_dtor(::game::states::lobby::CStateLobbyLoadMP *self);               /* 0x4d1260 */
::game::states::lobby::CStateLobbyLoadMP *CC_THISCALL S4R_CStateLobbyLoadMP_DeletingDtor(::game::states::lobby::CStateLobbyLoadMP *self, int flags); /* 0x4d1240 */
::game::states::lobby::CStateLobbyLoadMP *CC_THISCALL S4R_CStateLobbyLoadMP_Construct(::game::states::lobby::CStateLobbyLoadMP *self, int unused); /* 0x4d1180 */
bool CC_THISCALL S4R_CStateLobbyLoadMP_HandleEvent(::game::states::lobby::CStateLobbyLoadMP *self, const engine::CEvn_Event *ev); /* 0x4d1270 */
void CC_CDECL S4R_CStateLobbyLoadMP_SetupSettings(void); /* 0x4d1300 */
void CC_THISCALL S4R_CStateLobbyLoadMP_FillMapRecord(::game::states::lobby::CStateLobbyLoadMP *self, ::game::states::lobby::CStateLobbyLoadMP::Record *rec, const msvc6::MsvcString *title); /* 0x4d14c0 */

#endif
