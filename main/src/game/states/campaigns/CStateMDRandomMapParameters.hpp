/* game/states/campaigns/CStateMDRandomMapParameters.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSTATEMDRANDOMMAPPARAMETERS_HPP
#define S4R_CSTATEMDRANDOMMAPPARAMETERS_HPP

#include <stddef.h>
#include "msvc6.h"
#include "game/states/CGameState.hpp"

/* The random map parameters screen of the Single Player map settings (vtable 0x5DA114 in the original, RTTI
 * CStateMDRandomMapParameters). The factory 0x4DAB20 (cdecl, one int) allocates the object (12 bytes, 0xC) and runs the
 * constructor 0x4DAB80. The dialog is opened by Open (0x4DBC70) on g_currentDialog with the procedure 0x548070. */
namespace game::states::addons {
class CStateMDRandomMapParameters : public CGameState {
public:
    ~CStateMDRandomMapParameters() override;                 /* 0x4daf10 (the deleting dtor 0x4daef0 is the thunk below) */
    bool Run() override;                                     /* 0x4dbc00: a frame at most every 30 ms */
    void Open();                                             /* 0x4dbc70: OpenDialog(g_currentDialog, 0x548070) */
    static CGameState *CC_CDECL Create(int param);           /* 0x4dab20 */

    /* the render clock of Run (original globals, owned by this class): the flag byte (bit 0: the last render time is set)
       and the time of the last frame (timeGetTime) */
    static uint8_t &RenderFlags() { return GAME_VAR(uint8_t, 0x007B8859); }
    static DWORD &LastRender() { return GAME_VAR(DWORD, 0x007B885C); }
};
}

/* hook entry points: qualified calls with `this` in ECX (the state's own members, not virtual dispatch) */
bool CC_THISCALL S4R_CStateMDRandomMapParameters_Run(::game::states::addons::CStateMDRandomMapParameters *self);
::game::states::addons::CStateMDRandomMapParameters *CC_THISCALL S4R_CStateMDRandomMapParameters_DeletingDtor(
    ::game::states::addons::CStateMDRandomMapParameters *self, int flags);
void CC_THISCALL S4R_CStateMDRandomMapParameters_dtor(::game::states::addons::CStateMDRandomMapParameters *self);
void CC_THISCALL S4R_CStateMDRandomMapParameters_Open(::game::states::addons::CStateMDRandomMapParameters *self);

#endif
