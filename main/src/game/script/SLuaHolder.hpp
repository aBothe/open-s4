/* game/script/SLuaHolder.hpp - SLuaHolder */
#ifndef S4R_GAME_SCRIPT_SLUAHOLDER_HPP
#define S4R_GAME_SCRIPT_SLUAHOLDER_HPP

#include "msvc6.h"

namespace game::script {

/* the Lua state the script manager works with (a pointer to a holder of the lua_State, as the original keeps it) */
struct SLuaHolder {
    void *L;

    /* the current state of the linked Lua (0xA340E4): every lua_* call works on it */
    static void *&CurrentState() { return GAME_VAR(void *, 0x00A340E4); }
    /* makes this holder's state the current one */
    void Select() const { CurrentState() = L; }
};

} /* namespace game::script */

#endif
