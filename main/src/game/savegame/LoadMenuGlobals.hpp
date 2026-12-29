/* game/savegame/LoadMenuGlobals.hpp - the globals of the "Load Game" and "Load Type" menus and of the save list (the
 * in-game save dialog uses the scroll too). The struct is new: no class owns these addresses, the users are the two
 * menu states (CStateLoadGame.cpp, CStateLoadType.cpp) and SaveList.cpp. Holds only static accessors. */
#ifndef S4R_LOADMENUGLOBALS_HPP
#define S4R_LOADMENUGLOBALS_HPP

#include "game/LobbyScreenState.hpp"
#include "game/InGameDialogState.hpp"
#include "msvc6.h"

namespace game::savegame {

struct LoadMenuGlobals {
    /* the render timers of the two menus (RenderMenu in LoadStateCommon.hpp): the init flag and the last render tick */
    static uint8_t &TypeRenderInit() { return ::game::LobbyScreenState::Instance().loadTypeRenderInit; } /* function statics of the Run members */
    static DWORD &TypeLastRender() { return reinterpret_cast<DWORD &>(::game::LobbyScreenState::Instance().loadTypeLastRender); }
    static uint8_t &GameRenderInit() { return GAME_VAR(uint8_t, 0x007B75B8u); }
    static DWORD &GameLastRender() { return GAME_VAR(DWORD, 0x007B6610u); }

    static int &Selected() { return GAME_VAR(int, 0x00A15864u); }      /* index of the chosen save */
    static int &Scroll() { return GAME_VAR(int, 0x00A1586Cu); }        /* index of the first row */
    /* the first row of the save list; added to the row clicked. Written by 0x55E6A0 (reset to 0 when the dialog is shown)
     * and by 0x55EB3C (one row up or down, the wheel handlers 0x55E952 and 0x55E979) */
    static int &DialogScroll() { return ::game::InGameDialogState::Instance().dialogScroll; }
    /* [18]: name and text control of each row */
    static const int (*Rows())[2] { return reinterpret_cast<const int (*)[2]>(0x005FE01Cu); }
};

} /* namespace game::savegame */

#endif
