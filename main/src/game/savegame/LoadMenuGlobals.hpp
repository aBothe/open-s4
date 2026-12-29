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
    static uint8_t &GameRenderInit() { static uint8_t value{}; return value; }
    static DWORD &GameLastRender() { static DWORD value{}; return value; }

    static int &Selected() { static int value; return value; }      /* index of the chosen save */
    static int &Scroll() { static int value; return value; }        /* index of the first row */
    /* the first row of the save list; added to the row clicked. Written by 0x55E6A0 (reset to 0 when the dialog is shown)
     * and by 0x55EB3C (one row up or down, the wheel handlers 0x55E952 and 0x55E979) */
    static int &DialogScroll() { return ::game::InGameDialogState::Instance().dialogScroll; }
    /* [18]: name and text control of each row */
    static const int (*Rows())[2]
    {
        /* 0x5FE01C of the original */
        static constexpr int rows[18][2] = {
            {2343, 2344}, {2345, 2362}, {2346, 2363}, {2347, 2364}, {2348, 2365}, {2349, 2366},
            {2350, 2367}, {2351, 2368}, {2352, 2369}, {2353, 2370}, {2354, 2371}, {2355, 2372},
            {2356, 2373}, {2357, 2374}, {2358, 2375}, {2359, 2376}, {2360, 2377}, {2361, 2378},
        };
        return rows;
    }
};

} /* namespace game::savegame */

#endif
