/* game/savegame/LoadMenuGlobals.hpp - the globals of the "Load Game" and "Load Type" menus and of the save list (the
 * in-game save dialog uses the scroll too). The struct is new: no class owns these addresses, the users are the two
 * menu states (CStateLoadGame.cpp, CStateLoadType.cpp) and SaveList.cpp. Holds only static accessors. */
#ifndef S4R_LOADMENUGLOBALS_HPP
#define S4R_LOADMENUGLOBALS_HPP

#include "msvc6.h"

namespace game::savegame {

struct LoadMenuGlobals {
    /* the render timers of the two menus (RenderMenu in LoadStateCommon.hpp): the init flag and the last render tick */
    static uint8_t &TypeRenderInit() { return GAME_VAR(uint8_t, EXE_ADDRESS(0x007B75C8)); } /* function statics of the Run members */
    static DWORD &TypeLastRender() { return GAME_VAR(DWORD, EXE_ADDRESS(0x007B75C4)); }
    static uint8_t &GameRenderInit() { return GAME_VAR(uint8_t, EXE_ADDRESS(0x007B75B8)); }
    static DWORD &GameLastRender() { return GAME_VAR(DWORD, EXE_ADDRESS(0x007B6610)); }

    static int &Selected() { return GAME_VAR(int, EXE_ADDRESS(0x00A15864)); }      /* index of the chosen save */
    static int &Scroll() { return GAME_VAR(int, EXE_ADDRESS(0x00A1586C)); }        /* index of the first row */
    /* the first row of the save list; added to the row clicked. Written by 0x55E6A0 (reset to 0 when the dialog is shown)
     * and by 0x55EB3C (one row up or down, the wheel handlers 0x55E952 and 0x55E979) */
    static int &DialogScroll() { return GAME_VAR(int, EXE_ADDRESS(0x00A18258)); }
    /* [18]: name and text control of each row */
    static const int (*Rows())[2] { return reinterpret_cast<const int (*)[2]>(EXE_ADDRESS(0x005FE01C)); }
};

} /* namespace game::savegame */

#endif
